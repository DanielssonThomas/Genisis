"""Verify submitted #220 decks, bed boards and door clearances in the #217 room frame."""
import csv
import sys
from pathlib import Path

from Dwelling import Box, bounds, pieces, pose_rows, read_mesh, witness


def verify(path):
    bay = path.name.endswith("-bay")
    depth, width = (240, 240) if bay else (300, 400)
    prefix = "RoomBay" if bay else "Room"
    with (path / "anchors.csv").open(encoding="utf-8-sig") as file:
        rows = csv.reader(file)
        anchors = list(map(float, next(rows)))
        sides = [float(row[0]) for row in rows]
    assert len(sides) == (1 if bay else 2) and int(anchors[2]) == bay, path
    expected = 72 if path.name.startswith("stilt") else 26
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
    trace, _ = frames[165][selected]
    x, y, z = trace["location"]
    assert trace["assigned"] == [0, selected] and abs(z-20) < .1, (path, trace)
    assert any(b.lo[0] < x < b.hi[0] and b.lo[1] < y < b.hi[1] for b in boards), (path, trace)
    assert frames[186][selected] == frames[165][selected] or (
        trace["location"] == frames[186][selected][0]["location"] and
        frames[165][selected][1] == frames[186][selected][1]), (path, "reload")
    print(path.name, "clear cm", width, depth, "deck", expected, "places", len(boards), "sleep", x, y, z)


if __name__ == "__main__":
    for family in ("bough", "byre", "lodge", "stilt"):
        verify(Path(sys.argv[1]) / (family + "-main"))
        if family in ("lodge", "stilt"):
            verify(Path(sys.argv[1]) / (family + "-bay"))
