"""LOD0 survey in room-local centimetres. No physics or play dependencies."""
from dataclasses import dataclass
from itertools import combinations, product
from struct import iter_unpack
import csv
import json
from pathlib import Path
import sys


@dataclass(frozen=True)
class Box:
    lo: tuple
    hi: tuple

    def shift(self, offset):
        return Box(*(tuple(a+b for a, b in zip(p, offset)) for p in (self.lo, self.hi)))

    def span(self):
        return tuple(b-a for a, b in zip(self.lo, self.hi))

    def center(self):
        return tuple((a+b)/2 for a, b in zip(self.lo, self.hi))

    def union(self, other):
        return bounds([self.lo, self.hi, other.lo, other.hi])


def bounds(points):
    columns = list(zip(*points))
    return Box(tuple(map(min, columns)), tuple(map(max, columns)))


def contact(a, b):
    return all(x < v and y > u for x, y, u, v in zip(a.lo, a.hi, b.lo, b.hi))


def sweep(a, b, c, d):
    """Synchronized overlap interval for two linearly moving, resizing boxes."""
    start, end = 0., 1.
    for left, right, other, last in ((a, b, c, d), (c, d, a, b)):
        for x, y, u, v in zip(left.lo, right.lo, other.hi, last.hi):
            if x >= u and y >= v:
                return False
            if x >= u:
                start = max(start, (x-u)/(x-u-y+v))
            if y >= v:
                end = min(end, (u-x)/(y-v-x+u))
    return start < end


def clip(points, axis, plane, sign):
    """Clip the triangle against a half-space, retaining intersection witnesses."""
    result = []
    for i, b in enumerate(points):
        a = points[i-1]
        da, db = (a[axis]-plane)*sign, (b[axis]-plane)*sign
        if (da < 0) != (db < 0):
            result.append(tuple(x+(y-x)*da/(da-db) for x, y in zip(a, b)))
        if db >= 0:
            result.append(b)
    return result


def witness(box, triangles):
    for tri in triangles:
        poly = tri
        for axis in range(3):
            poly = clip(poly, axis, box.lo[axis]+.001, 1)
            poly = clip(poly, axis, box.hi[axis]-.001, -1)
            if not poly:
                break
        if poly:
            return poly[0]


def report_path(trace, start, end, obstacles):
    # Covers both sampled poses and the space between. Diagonal sweeps overestimate.
    envelope = start.union(end)
    hits = []
    for name, triangles in obstacles.items():
        point = witness(envelope, triangles)
        if point is not None:
            hits.append(dict(trace, obstacle=name, witness=point, envelope=vars(envelope)))
    return hits


def opening(triangles, inner=-76):
    """Bottleneck on approach, plus centre-line headroom from deck datum."""
    lateral, overhead = [], []
    for tri in triangles:
        part = clip(clip(tri, 0, -180, 1), 0, inner, -1)
        if not part:
            continue
        low = clip(clip(part, 2, 1, 1), 2, 140, -1)
        if low:
            a, b = [v[1] for v in (bounds(low).lo, bounds(low).hi)]
            lateral.append(max(0, a, -b))
        line = clip(clip(part, 1, 0, 1), 1, 0, -1)
        overhead.extend(v[2] for v in line if v[2] > 1)
    return (2*min(lateral) if lateral else None, min(overhead, default=None))


def pieces(triangles):
    """Group submitted faces by shared corner, preserving disconnected timbers."""
    parents = {}

    def root(p):
        while parents.setdefault(p, p) != p:
            parents[p] = parents[parents[p]]
            p = parents[p]
        return p

    for a, b, c in triangles:
        for point in (b, c):
            parents[root(point)] = root(a)
    groups = {}
    for tri in triangles:
        groups.setdefault(root(tri[0]), []).append(tri)
    return groups.values()


def divide(scene, spacious=False):
    result = {}
    for label, triangles in scene.items():
        for number, group in enumerate(pieces(triangles)):
            box = bounds(p for tri in group for p in tri)
            x, y, z = box.center()
            width, depth, height = box.span()
            name = label
            # Identify the procedural boards by measured extent and location.
            if label == "inside":
                if spacious and abs(max(width, depth)-200) < .1 and abs(z-14) < .1:
                    name = "bed"
                elif spacious and abs(x+110) < 35 and abs(y+100) < 35 and z < 22:
                    name = "hearth"
                elif spacious and abs(x+120) < .1 and abs(y-108) < .1 and abs(z-39) < .1:
                    name = "bench"
                elif spacious:
                    name = "pillow" if 25 < z < 37 and max(width, depth) > 85 else "cutaway"
                elif abs(width-134) < .1 and abs(z-14) < .1:
                    name = "bed"
                elif x < -50 and z < 40 and height < 42:
                    name = "pillow"
                elif abs(x-63) < 40 and abs(y) < 34 and z < 38:
                    name = "hearth"
                else:
                    name = "cutaway"
            if label.endswith("Frame") and height > 60 and width < 40 and x < -70:
                name += ".post"
            result[f"{name}.{number}"] = group
    return result


def read_mesh(path):
    scene = {}
    with path.open(encoding="utf-8-sig") as source:
        for label, *values in csv.reader(source):
            coords = list(map(float, values))
            if len(coords) != 9:
                raise ValueError(f"Bad triangle in {path}")
            scene.setdefault(label, []).append(tuple(zip(*[iter(coords)]*3)))
    return scene


def measure(path):
    shell = read_mesh(path / "shell.csv")
    inside = read_mesh(path / "inside.csv")
    prefix = "RoomBay" if path.name.endswith("-bay") else "Room"
    spacious = prefix + "Boards" in shell
    if spacious:
        # Compare like roles in the two kits. Keep original identifiers in shell.csv.
        shell = {k.removeprefix(prefix): v for k, v in shell.items()}
    if "Boards" not in shell or ("rack" not in shell and path.name.endswith("-main")) or "inside" not in inside:
        raise ValueError(f"Incomplete submissions in {path}")
    structural = [tri for key, group in shell.items()
                  if key.endswith(("Roof", "Frame", "Wall")) for tri in group]
    if not all(any(k.endswith(end) for k in shell) for end in ("Roof", "Frame", "Wall")):
        raise ValueError(f"Incomplete shell in {path}")
    closed = divide(shell)
    opened = divide({"inside": inside["inside"]}, spacious)
    surfaces = {**closed, **opened}
    extents = {k: bounds(p for tri in group for p in tri) for k, group in surfaces.items()}
    floor = bounds(p for tri in shell["Boards"] for p in tri)
    fits = {k: v for k, v in extents.items() if k.startswith(("bed.", "hearth.", "rack."))}
    if not any(k.startswith("bed.") for k in fits):
        raise ValueError(f"No measured bed in {path}")
    overlaps = []
    for (a, first), (b, second) in combinations(fits.items(), 2):
        if a.partition(".")[0] == b.partition(".")[0] or not contact(first, second):
            continue
        point = witness(first, surfaces[b]) or witness(second, surfaces[a])
        if point:
            overlaps.append(dict(pair=[a, b], witness=point))
    shell_only = opening(structural)
    assembled = structural + shell.get("rack", []) + inside["inside"]
    furnished = opening(assembled)
    approach = opening(assembled, -96)
    blockers = [key for key, group in surfaces.items()
                if key.startswith(("bed.", "hearth.", "rack.", "pillow.")) and opening(group)[0] == 0]
    return dict(door_cm=shell_only, furnished_cm=furnished, threshold_cm=approach,
                approach_blockers=blockers, floor=vars(floor),
                limits={k: vars(v) for k, v in extents.items()}, furniture=overlaps), surfaces, extents


def floor_grid(surfaces, limits, deck):
    """Estimate supported and furnished area by 5 cm pixel centres, without double counting."""
    cells = set()
    for name, group in surfaces.items():
        if not name.startswith("Boards."):
            continue
        for tri in group:
            shape = clip(tri, 2, deck.hi[2]-6, 1)
            if not shape:
                continue
            box = bounds(shape)
            for x in range(int(box.lo[0]//5), int(box.hi[0]//5)+1):
                line = clip(clip(shape, 0, x*5+2.5, 1), 0, x*5+2.5, -1)
                if line:
                    edge = bounds(line)
                    cells.update((x*5+2.5, y*5+2.5)
                                 for y in range(int(edge.lo[1]//5), int(edge.hi[1]//5)+1)
                                 if edge.lo[1] <= y*5+2.5 <= edge.hi[1])
    if not cells:
        raise ValueError("No deck samples")
    occupied = [b for k, b in limits.items() if not k.startswith(("Boards.", "Bed.", "Sill.", "Piles."))
                and b.hi[2] > 1 and b.lo[2] < 170]
    free = {(x, y) for x, y in cells if not any(
        b.lo[0] <= x <= b.hi[0] and b.lo[1] <= y <= b.hi[1] for b in occupied)}
    return dict(sample_cm=5, projected_cm2=25*len(cells), available_proxy_cm2=25*len(free),
                deck_top_cm=deck.hi[2])


def pose_rows(path, anchors):
    frames = {}
    with (path / "poses.csv").open(encoding="utf-8-sig") as source:
        for row in csv.reader(source):
            frame, seconds, index, actor = map(int, row[:4])
            pose = row[4]
            task, intent, load, owner, bay = map(int, row[5:10])
            coords = list(map(float, row[10:]))
            if len(coords) != 12 or index in frames.setdefault(frame, {}):
                raise ValueError(f"Bad sample in {path} at {frame}")
            box = Box(tuple(coords[6:9]), tuple(coords[9:12]))
            if not all(d > 0 for d in box.span()):
                raise ValueError(f"Invalid pose in {path} at {frame}")
            trace = dict(seed=anchors[0], frame=frame, seconds=seconds, actor=actor, slot=index,
                         pose=pose, task=task, intent=intent, load=load, assigned=[owner, bay],
                         room=path.name, location=coords[3:6], navigation=coords[:3])
            frames[frame][index] = trace, box
    if not all(set(row) == {0, 1} for row in frames.values()):
        raise ValueError("Missing subject")
    return frames


def ceiling(surfaces, x, y, height):
    gap = None
    for name, group in surfaces.items():
        if not name.partition(".")[0].endswith(("Frame", "Roof", "Wall")):
            continue
        for tri in group:
            line = clip(clip(tri, 0, x, 1), 0, x, -1)
            line = clip(clip(line, 1, y, 1), 1, y, -1)
            for p in line:
                if p[2] >= height:
                    gap = p[2]-height if gap is None else min(gap, p[2]-height)
    return gap


def skin(path, frame, slot):
    stem = path / f"skin-{frame}-{slot}"
    points = list(iter_unpack("<fff", stem.with_suffix(".xyz").read_bytes()))
    indices = stem.with_suffix(".tri").read_bytes()
    if not points or not indices:
        raise ValueError(f"No rendered corners: {stem}")
    return [(points[a], points[b], points[c]) for a, b, c in iter_unpack("<III", indices)]


def minus(a, b):
    return tuple(x-y for x, y in zip(a, b))


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def cross(a, b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])


def pierce(edges, face):
    """Strict segment through triangle interior. Coplanar contact is inconclusive."""
    a, b, c = face
    e, f = minus(b, a), minus(c, a)
    normal = cross(e, f)
    for i, p in enumerate(edges):
        step = minus(edges[i-1], p)
        denom = dot(normal, step)
        if abs(denom) < 1e-8:
            continue
        t = dot(normal, minus(a, p))/denom
        if not 0 < t < 1:
            continue
        point = tuple(x+t*y for x, y in zip(p, step))
        d = minus(point, a)
        u = dot(cross(d, f), normal)
        v = dot(cross(e, d), normal)
        if u > 0 and v > 0 and u+v < dot(normal, normal):
            return point


def voxels(triangle):
    envelope = bounds(triangle)
    return product(*(range(int(a//12), int(b//12)+1) for a, b in zip(envelope.lo, envelope.hi)))


def crossings(trace, subject, obstacles):
    """First confirmed triangle crossing per object. Preserve both triangles."""
    buckets = {}
    for key, group in obstacles.items():
        for tri in group:
            for cell in voxels(tri):
                buckets.setdefault(cell, []).append((key, tri))
    found = {}
    for tri in subject:
        for cell in voxels(tri):
            for key, face in buckets.get(cell, ()):
                if key in found or not contact(bounds(tri), bounds(face)):
                    continue
                point = pierce(tri, face) or pierce(face, tri)
                if point:
                    found[key] = dict(trace, obstacle=key, witness=point, body_face=tri, obstacle_face=face)
    return list(found.values())


def capture_gaps(room):
    seen = room["observed"]
    missing = [key for key in ("sleep_query", "motion_inside", "paused_reload", "matched_poses")
               if not seen[key]]
    for leg in ("offline_approach_cm", "offline_departure_cm"):
        if seen[leg] >= 0:
            missing.append(leg)
    for prop in ("pole", "axe"):
        if prop not in room["equipment"]:
            missing.append(prop)
    return missing


def compare(path, seed=731):
    report, surfaces, limits = measure(path)
    with (path / "anchors.csv").open(encoding="utf-8-sig") as source:
        rows = csv.reader(source)
        anchors = list(map(float, next(rows)))
        slots = [float(row[0]) for row in rows]
    if len(anchors) != 15 or anchors[:2] != [seed, 0] or len(slots) != anchors[4]:
        raise ValueError(f"Missing anchors: {path}")
    actor = int(anchors[2])
    report.update(seed=anchors[0], owner=0, bay=actor, orientation=anchors[3],
                  places=anchors[4], site_m=anchors[5:7], deck_cm=anchors[7],
                  bed_y_cm=anchors[8], entry_cm=anchors[9:12], service_cm=anchors[12:15])
    report["area"] = floor_grid(surfaces, limits, Box(**report["floor"]))
    frames = pose_rows(path, anchors)
    required = set(range(12, 229, 4)) | {150, 165, 179, 186, 309, 337} | set(range(230, 294, 3))
    if set(frames) != required:
        raise ValueError(f"Missing pose frames: {path} {required.symmetric_difference(frames)}")
    for image in ("follow", "paused", "reload", "exit", "passing", "load", "tool"):
        if not (path / (image + ".png")).read_bytes().startswith(b"\x89PNG\r\n\x1a\n"):
            raise ValueError(f"Missing {image} in {path}")
    paused = frames[165][actor]
    after = frames[186][actor]
    report["pause_reload"] = dict(
        seconds=[frames[n][actor][0]["seconds"] for n in (150, 165, 179, 186)],
        same_bounds=paused[1] == after[1],
        anchor_delta_cm=[a-b for a, b in zip(paused[0]["location"], after[0]["location"])])
    shell = {k: group for k, group in surfaces.items()
             if not k.startswith(("Boards.", "Sill.", "Piles.", "Bed.", "cutaway."))}
    # Do the broad phase once per piece. Only clip triangles near this envelope.
    def near(box):
        return {k: group for k, group in shell.items() if contact(box, limits[k])}

    findings, paths, previous, occupied, carried = [], [], {}, [], {}
    report["surface_crossings"] = []
    for frame, pair in sorted(frames.items()):
        exact = frame in (84, 165, 208, 251, 309, 337)
        if exact:
            skins = {i: skin(path, frame, i) for i in (0, 1)}
        prior = previous if frame <= 228 or 230 < frame <= 293 else {}
        for i, (trace, box) in pair.items():
            if frame in (309, 337) and i == 1:
                key = "pole" if frame == 309 else "axe"
                objects = read_mesh(path / ("load.csv" if frame == 309 else "tool.csv"))
                if not objects.get(key):
                    report.setdefault("unmeasured", []).append(key)
                else:
                    prop = bounds(p for tri in objects[key] for p in tri)
                    carried[key] = dict(bounds=vars(prop), **trace)
                    report["surface_crossings"].extend(crossings(dict(trace, held=key), objects[key], near(prop)))
                    findings.extend(report_path(dict(trace, carried=key), prop, prop, near(prop)))
                    box = box.union(prop)
            if exact:
                geometry = near(box)
                if i == 0 and contact(box, pair[1][1]):
                    geometry["resident."+str(pair[1][0]["actor"])] = skins[1]
                report["surface_crossings"].extend(crossings(trace, skins[i], geometry))
            start = prior.get(i, (trace, box))[1]
            record = dict(trace, from_frame=prior.get(i, (trace, box))[0]["frame"])
            candidates = near(start.union(box))
            hits = report_path(record, start, box, candidates)
            for hit in hits:
                hit["sampled"] = witness(box, candidates[hit["obstacle"]]) is not None
                hit["shell_state"] = "assembled comparison"
            findings.extend(hits)
            paths.append(dict(record, bounds=vars(box)))
            if i == actor or frame >= 230:
                occupied.append((trace, box))
        first, second = (pair[i][1] for i in (0, 1))
        if sweep(prior.get(0, pair[0])[1], first, prior.get(1, pair[1])[1], second):
            findings.append(dict(pair[0][0], obstacle=pair[1][0], sampled=contact(first, second),
                                 envelope=[vars(first), vars(second)]))
        previous = pair
    report["paths"] = paths
    report["equipment"] = carried
    report["findings"] = findings
    report["turn_diameter_cm"] = max((x*x+y*y)**.5 for _, box in occupied for x, y, _ in [box.span()])
    report["rack_measured"] = any(k.startswith("rack.") for k in limits)
    report["bench"] = [k for k in limits if k.startswith("bench.")] or "no dedicated mesh observed in this fixture"
    report["clearances"] = {}
    for key, box in limits.items():
        name = key.partition(".")[0]
        if name not in ("bed", "rack", "hearth") and ".post." not in key:
            continue
        x, y, _ = box.center()
        report["clearances"][key] = {
            "size_cm": box.span(),
            "to_entry_cm": [max(0, a-point, point-b) for a, point, b in zip(
                box.lo, report["entry_cm"], box.hi)],
            "under_cm": box.lo[2],
            "overhead_cm": ceiling(surfaces, x, y, box.hi[2]),
            "opening_cm": opening(surfaces[key]),
        }
    report["stage_sizes_cm"] = {}
    for phase, lo, hi in (("approach", 12, 65), ("sleep", 65, 186), ("departure", 191, 228),
                          ("passing", 230, 293), ("delivery", 309, 309), ("tool", 337, 337)):
        samples = [b for t, b in occupied if lo <= t["frame"] <= hi]
        report["stage_sizes_cm"][phase] = dict(
            largest_cm=list(map(max, zip(*(box.span() for box in samples)))),
            turn_cm=max((x*x+y*y)**.5 for box in samples for x, y, _ in [box.span()]))
    report["calculated"] = {
        "passing_proxy_cm": max(sum(frames[n][i][1].span()[1] for i in (0, 1)) for n in range(230, 294, 3)),
        "entry_to_service_cm": sum((a-b)**2 for a, b in zip(
            report["entry_cm"], report["service_cm"]))**.5,
        "bed_centres_y_cm": slots,
    }
    report["observed"] = {
        "sleep_query": paused[0]["assigned"] == [0, actor],
        "motion_inside": abs(paused[0]["location"][0]) < 117,
        "offline_approach_cm": frames[12][actor][0]["navigation"][0]-paused[0]["navigation"][0],
        "offline_departure_cm": frames[228][actor][0]["navigation"][0]-frames[192][actor][0]["navigation"][0],
        "paused_reload": report["pause_reload"]["same_bounds"] and len(set(report["pause_reload"]["seconds"])) == 1,
        "passing_order_swapped": (frames[230][0][0]["location"][1] - frames[230][1][0]["location"][1]) *
                                 (frames[293][0][0]["location"][1] - frames[293][1][0]["location"][1]) < 0,
    }
    report["observed"]["passing_navigation_swapped"] = (
        (frames[230][0][0]["navigation"][1] - frames[230][1][0]["navigation"][1]) *
        (frames[293][0][0]["navigation"][1] - frames[293][1][0]["navigation"][1]) < 0)
    snapshots = {n: frames[n][actor] for n in (150, 165, 179, 186)}
    report["observed"]["matched_poses"] = all(
        pose[0]["location"] == paused[0]["location"] and pose[0]["actor"] == paused[0]["actor"]
        for pose in snapshots.values())
    return report


def main(folder, seed=731):
    root = Path(folder)
    studies = {}
    for family in ("bough", "byre", "lodge", "stilt"):
        for room in (("main", "bay") if family in ("lodge", "stilt") else ("main",)):
            case = f"{family}-{room}"
            result = compare(root / case, seed)
            studies[case] = result
            print(case, result["door_cm"], result["furnished_cm"], result["area"],
                  len(result["findings"]), result["observed"], result.get("unmeasured", []))
    (root / "rooms.json").write_text(json.dumps(studies, indent=2, allow_nan=False), encoding="utf-8")
    missing = {case: capture_gaps(r) for case, r in studies.items() if capture_gaps(r)}
    if missing:
        raise SystemExit(f"Capture gaps: {missing}. Keep raw data and inspect rooms.json.")


if __name__ == "__main__":
    main(sys.argv[1], 47 if sys.argv[2:] == ["--checked"] else 731)
