# Craft 3D handover · Riverbank and red fox

[General techniques](#general-techniques) · [Genisis case files](#genisis-case-files) · [Failure and recovery](#failure-and-recovery) · [Export](#export) · [Review](../../Saved/Ecology/Review.html)

The branch includes stills of the [birch](../Ecology/Birch.jpg), [willow](../Ecology/Willow.jpg), [staged fox](../Ecology/Fox.jpg), [wild fox](../Ecology/Foraging.jpg), [night lighting](../Ecology/Night.jpg), [ground panel](../Ecology/Inspection.jpg) and [overview](../Ecology/Valley.jpg). The larger originals and movies below are local review outputs.

## General techniques

* Check scale with a profile, head-on view, rear view and elevated three-quarter view. Read the dark silhouette first. Test both a still and the extremes of motion under the actual game camera.
* Design the tree from its structural skeleton. Taper the leader, offset each branch around the trunk, let each spray follow the branch and reserve negative space between levels. Use a different arrangement of boughs and leaves to express a hanging species. Recolouring the same crown is a weak species cue.
* Build a quadruped around the rib cage, pelvis, shoulder, hock and ground contacts. Vary cross sections along the spine. Use a continuous paint field on the profile for underside colour. Keep the muzzle and ears clear of the shoulder in projection. Anchor the brush inside the rump throughout the cycle.
* Audit every baked frame, including transitions. Compare each evaluated edge with its own rest length, skip tiny edges, check finite coordinates and record the lowest point. A long edge is a reason to inspect the shoulder, throat or hip in motion. A scalar maximum cannot establish a convincing pose.
* Review imported materials, joint bindings, duration and reduction levels in a second editor process. A successful export only establishes that the interchange file could be written.

## Genisis case files

The installed Craft 3D index and its Blender, vegetation, anatomy, animation, Unreal, verification and Genisis references informed this work. The accepted sources provided art direction and shared utilities. No external model, image texture, premade animation or rig was imported. No skill or plugin was edited.

| Case | Editable source and authoring | Visual evidence |
| --- | --- | --- |
| Silver birch | [Riverbank.blend](../../Art/Ecology/Riverbank.blend) and [riverbank.py](../../Art/Ecology/riverbank.py). Two trees, high ivory leader with broken dark scars, ascending side branches and small tiered sprays. The birch is on the right in the mixed stand. | [Blender](../../Saved/Ecology/FBX/SilverBirch3.png) · [High](../../Saved/Ecology/Final2Detail/Spruce.png) · [Low](../../Saved/Ecology/Final0Detail/Spruce.png) |
| River willow | The same file contains both stockier willows. Lower, wider elbows carry folded pendant blades. Their tips stop above the root plane. | [Blender](../../Saved/Ecology/FBX/RiverWillow3.png) · [High](../../Saved/Ecology/Final2Detail/Willow.png) · [Bank](../../Saved/Ecology/Final2Detail/Shore.png) |
| Harvest patches | Broad leaves and upright violet spikes distinguish restorative herbs from russet caps. A single instanced patch represents one harvest pool. | [Herbs](../../Saved/Ecology/Final2Detail/Herbs.png) · [Fungi](../../Saved/Ecology/Final2Detail/Fungi.png) |
| Red fox | [Fox.blend](../../Art/Ecology/Fox.blend) and [fox.py](../../Art/Ecology/fox.py). Original profiles, ear and brush geometry, dark feet, pale jaw, throat and brush tip. Editable skeleton built with the project's anatomy helpers, with 18 actions at 30 Hz. | [Side](../../Saved/Ecology/FBX/Fox1.png) · [Quarter](../../Saved/Ecology/FBX/Fox3.png) · [Unreal](../../Saved/Ecology/Final2Detail/Fox.png) · [Motion](../../Saved/Ecology/Final2Fox.mp4) |

Blender inspection of the original geometry established scale in centimetres. The hare spanned 63 × 30 × 58, deer 145 × 55 × 163, boar 151 × 53 × 86, bear 210 × 80 × 124 and Mara 78 × 79 × 189. Compare the fox's high triangular ears, pointed mask and long cream-tipped brush at game scale. Retain the protected wildlife modules and imported paths. Compare [wildlife lessons](../Wildlife-lessons.md), [M1 recovery](../M1-Recovery.md) and [M3.2](../Wildlife-3.2.md).

## Failure and recovery

1. A deep feeding crouch placed geometry about 4 cm below the floor. Reducing the body drop from 9 to 4.5 cm recovered contact. In the export audit the minimum rounds to zero for every clip. The largest edge ratio remains 2.024 on Eat and Drink. Review the throat and front legs at 14–18 seconds. Rush reaches 1.423. This is a deformation diagnostic, with no claim of perfect skinning.
2. A full static mesh editor subsystem was unavailable in the Python commandlet. The working path uses the full editor with `-ExecutePythonScript`, the legacy FBX reader and NullRHI, followed by a fresh read-back. Reuse M_WoodPaint and M_Paint. Never write into those packages. Keep generated FBX under Saved.
3. In the first close-up a foreground plant obscured the fox's feet. Moving the staged subject onto a track made the ground contact visible. The first tree camera also activated the game's foreground clearance. Disable conversation framing for individual stands, then choose open specimens. These are review controls. They leave the game camera and traveller movement alone.
4. SilverBirch, BirchGrove, RiverWillow, WillowGrove, Herbs and Fungi have three static LOD slots with target fractions 1, .49 and .17. The fox uses one skinned mesh and asynchronous prefetch with the established pose player. Geometry reduction for the fox remains open. Check its first appearance and tail silhouette after any reduction.

## Export

Use Blender 5.3.1, UE 5.7 and the editor module built from this worktree. Acquire the [machine lock](../Ecology.md#reproduction) first. Use a disposable project copy when testing reimport. Preserve hand edits before generating. From the project root run one of these commands.

```powershell
# Export the editable blends, import and open a second editor to read back
./Tools/Ecology/Assets.ps1 -Edit
# Only regenerate a family from Python, replacing its editable blend
./Tools/Ecology/Assets.ps1 -Family plants -BakeOnly
# Use existing Saved/Ecology/FBX files
./Tools/Ecology/Assets.ps1 -ImportOnly
# Verify existing imports against the action manifest
./Tools/Ecology/Assets.ps1 -ReadBack
```

[Export and audit](../../Tools/Ecology/Bake.py) · [Import and read-back](../../Tools/Ecology/Import.py) · [Audit log](../../Saved/FixArt.log). Use `-Family animal` to isolate the fox. Keep local edits on their own commit. Recover the first complete M5 art set from `88b1f62` into a separate directory and compare before replacing any local work. M5 owns only Art/Ecology, Content/Art/Ecology and Content/Art/Wildlife/Fox. Run both existing protection checks through Tools/Check.ps1. Independent approval remains pending.
