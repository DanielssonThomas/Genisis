"""Verify submitted #220 decks, bed boards and door clearances in the #217 room frame."""
import csv
import sys
from collections import Counter
from pathlib import Path

from Dwelling import Box, bounds, divide, pieces, pose_rows, read_mesh, witness


def check_paths(path, shell, inside, bay):
    seen = Counter()
    fittings = divide({"inside": inside}, spacious=True)
    if not bay:
        for role in ("bench.", "hearth."):
            assert any(k.startswith(role) for k in fittings), (path, "missing", role)
    # Keep the walkable woven mat at floor level. No wall, roof or other
    # fitting may intrude into the approach, including the final turn.
    solids = dict(shell)
    for key, group in fittings.items():
        box = bounds(p for tri in group for p in tri)
        if (box.hi[2] <= 8.01 and box.lo[2] >= -.01 and box.lo[0] >= -12 and
                box.hi[0] <= 52 and box.lo[1] >= -22 and box.hi[1] <= 22):
            continue
        solids[key] = group
    with (path / "routes.csv").open(encoding="utf-8-sig") as file:
        for service, *values in csv.reader(file):
            x, y, dx, dy = map(float, values)
            assert min(dx, dy) >= 50, (path, service, dx, dy)
            swept = Box((x-dx, y-dy, .1), (x+dx, y+dy, 210))
            for name, triangles in solids.items():
                hit = witness(swept, triangles)
                assert hit is None, (path, "blocked service", service, name, hit)
            seen[service] += 1
    expected = Counter(bed=2, talk=6)
    if not bay:
        expected.update(guest=2, bench=2, hearth=2, work=2, basket=2, shelf=2)
    assert seen == expected, (path, seen)


def check_timber(path, depth, width, raised, checked):
    # Include the structural walls, the apron and every tread. Stock should
    # remain recoverable even below a raised floor, so compare projections.
    front, side = depth / 2 + 25, width / 2 + 25
    end = front + 120 + (104 if raised else 26)
    hits = []
    with (path / "timber.csv").open(encoding="utf-8-sig") as file:
        for row in csv.reader(file):
            x0, y0, _, x1, y1, _ = map(float, row)
            if ((x0 <= front and x1 >= -front and y0 <= side and y1 >= -side) or
                    (x0 <= -front and x1 >= -end and y0 <= 64 and y1 >= -64)):
                hits.append(row)
    if checked:
        assert not hits, (path, "timber intrusion", hits[0])
    elif path.name == "lodge-bay":
        assert hits, (path, "missing fixed-site obstruction")
    print(path.name, "stock intrusions", len(hits))


def verify(path, checked):
    bay = path.name.endswith("-bay")
    depth, width = (240, 240) if bay else (300, 400)
    prefix = "RoomBay" if bay else "Room"
    with (path / "anchors.csv").open(encoding="utf-8-sig") as file:
        rows = csv.reader(file)
        anchors = list(map(float, next(rows)))
        sides = [float(row[0]) for row in rows]
    assert len(sides) == (1 if bay else 2) and int(anchors[2]) == bay, path
    expected = 72 if path.name.startswith("stilt") else 26
    check_timber(path, depth, width, expected == 72, checked)
    assert abs(anchors[7] - expected) < .02, (path, "board top above ground", anchors[7], expected)
    shell = read_mesh(path / "shell.csv")
    inside = read_mesh(path / "inside.csv")["inside"]
    deck = bounds(p for t in shell[prefix + "Boards"] for p in t)
    assert abs(deck.hi[2]) < .02 and deck.lo[0] <= -depth/2 and deck.hi[0] >= depth/2, (path, deck)
    assert deck.lo[1] <= -width/2 and deck.hi[1] >= width/2, (path, deck)
    for role in ("Wall", "Roof", "Frame"):
        assert any(k.startswith(prefix) and k.endswith(role) for k in shell), (path, role)
    # Open, furnished and closed submissions share one datum. Exclude the
    # support surface itself, never the low front rail, jambs or bedding.
    entrance = Box((-depth/2-145, -60, .1), (-depth/2+120, 60, 210))
    for name, triangles in list(shell.items()) + [("cutaway", inside)]:
        hit = witness(entrance, triangles)
        assert hit is None, (path, "blocked entrance", name, hit)
    check_paths(path, shell, inside, bay)
    boards = []
    for group in pieces(inside):
        box = bounds(p for tri in group for p in tri)
        x, y, z = box.span()
        if abs(box.hi[2]-20) < .1 and abs(max(x, y)-200) < .1 and abs(min(x, y)-100) < .1:
            boards.append(box)
    assert len(boards) == len(sides), (path, "sleeping places", boards)
    for box, side in zip(sorted(boards, key=lambda b: b.center()[1]), sorted(sides)):
        assert abs(side-box.center()[1]) < .1, (path, "bed side", box, side)
        assert all(abs(p[0]) <= depth/2+.1 and abs(p[1]) <= width/2+.1 for p in (box.lo, box.hi)), box
    frames = pose_rows(path, anchors)
    selected = int(bay)
    # A straight line from the bed to outside cut across the front wall at
    # frame 208. Check the real approach and exit samples at the threshold.
    for phase, lo, hi in (("arriving", 12, 150), ("leaving", 191, 228)):
        samples = [v[selected][0]["location"] for n, v in frames.items() if lo <= n <= hi]
        threshold = [p for p in samples if -50 <= p[0]+depth/2 <= 25]
        assert threshold, (path, phase, "missing doorway sample")
        for x, y, z in threshold:
            assert abs(y) <= 10.01 and abs(z) < .1, (path, phase, "off landing", x, y, z)
    trace, _ = frames[165][selected]
    x, y, z = trace["location"]
    assert trace["assigned"] == [0, selected] and abs(z-20) < .1, (path, trace)
    assert any(b.lo[0] < x < b.hi[0] and b.lo[1] < y < b.hi[1] for b in boards), (path, trace)
    after, body = frames[186][selected]
    assert trace["location"] == after["location"] and frames[165][selected][1] == body, (path, "reload")
    print(path.name, "clear cm", width, depth, "deck", expected, "places", len(boards), "sleep", x, y, z)


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[2] not in ("--fixed", "--checked"):
        sys.exit("RoomCheck.py SURVEY_DIRECTORY (--fixed | --checked)")
    checked = sys.argv[2] == "--checked"
    for family in ("bough", "byre", "lodge", "stilt"):
        verify(Path(sys.argv[1]) / (family + "-main"), checked)
        if family in ("lodge", "stilt"):
            verify(Path(sys.argv[1]) / (family + "-bay"), checked)
