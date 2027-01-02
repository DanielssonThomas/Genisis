"""Reopen the authored source and check both endpoints in UE coordinates."""
import math
from pathlib import Path
import bpy
from mathutils import Matrix

source = Path(__file__).resolve().parents[2] / "Art/Architecture/Entrances.blend"
assert source.exists(), "Missing entrance kit"
bpy.ops.wm.open_mainfile(filepath=str(source))
assert abs(bpy.context.scene.unit_settings.scale_length - .01) < 1e-6
for name in ("EntryPivot", "EntryLeaf", "EntryLatch", "EntryWeave", "EntryRoll", "EntryPull"):
    obj = bpy.data.objects[name]
    assert obj.matrix_world == Matrix.Identity(4)
    assert obj.data.color_attributes['Paint'] and obj.data.uv_layers['Surface']
    points = [v.co for v in obj.data.vertices]
    assert all(math.isfinite(x) for v in points for x in v)
    if name == "EntryLeaf":
        assert max(-v.y for v in points) >= 125
        assert min(v.z for v in points) >= 0 and max(v.z for v in points) <= 210
        # A quarter turn about the pin puts mesh X across the front.
        assert max(v.x for v in points) <= 10
    if name == "EntryWeave":
        assert min(v.z for v in points) <= -200 and max(v.z for v in points) <= 0
    print(name, len(points), "vertices")
