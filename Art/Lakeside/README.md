# Lakeside art sources

Open the seven approved cast scenes in Blender 5.3.1. Mara, Finn, Linn, Birch and the two winter variants share a 17-bone rig. Hare uses its own 12-bone rig. The Unreal packages under `Content/Art/Lakeside` include the original meshes, three separate necklace meshes, two skeletons, nine clips and `M_Paint`. Keep the package paths intact.

From the project root run `.\Tools\Lakeside\Baseline.ps1` to check the pinned files. See the [recovery handover](../../Evidence/M1-Recovery.md) for per-family restores, trial exports and known defects.

The original generators remain intact for provenance. Running `export.py` in this directory can overwrite the approved sources. Use `Tools/Lakeside/Assets.ps1` for an isolated export and import with Blender 5.3.1 and UE 5.9.0. The woodland generator uses `woodland_forms.py` in its temporary project and its own material. The later character experiments in `identity.py`, `portrait.py`, `tailor.py` and `bind.py` are inactive.
