# Editing the movement library

## Milestone 3.1

The [Dialogue](Dialogue/Mara.blend) and [Handling](Handling/Mara.blend) scenes are independent action sets on copies of the original rig. In Blender 5.3.1 select Armature and pick an action in the Action Editor. [dialogue.py](dialogue.py) owns Refuse, Question and Reassure. [handling.py](handling.py) owns LiftStock, Drive, Fell and Quarry. They reuse the M3 arm and stance helpers. Preview both endpoints at 30 fps. LiftStock ends in Cradle and must never loop.

Edit the relevant generator or save named action overrides in `Overrides/<Batch>/Mara.blend`, preserving names, slots, fake users and duration as described below. Keep the approved scenes and Generated directory untouched. Close Unreal and commit or copy the working variant before baking. Run **only the changed batch** from the project root.

```powershell
$batch='Dialogue'  # or Handling
$blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe"
./Tools/Motion/Assets.ps1 -Batch $batch
& $blender -b --factory-startup --python-exit-code 1 --python Tools/Motion/Wardrobe.py -- --batch $batch
& $blender -b --factory-startup --python-exit-code 1 --python Tools/Motion/InspectPose.py -- --batch $batch
./Tools/Check.ps1
```

Batch export writes the editable scene in its own folder and the FBX, manifest and import log under Saved/Motion. Run one batch at a time. Only animation is imported into `/Game/Art/Expression` on Mara_Skeleton. Inspect the dry pose sheets, clearance and deformation logs, asset diff and [runtime checks](../../Evidence/Expression-3.1.md). Unreal can add a local Android file-server token to DefaultEngine.ini. Exclude that generated change. The original unqualified Assets command below rebuilds M3 and is unnecessary for M3.1.

This folder owns the extra actions. The original scenes and shaders are pinned in [Lakeside](../Lakeside/README.md). Never save over those originals. The generated scenes are complete, editable working copies. Only actions cross back into Unreal.

## Make an edit that survives regeneration

1. Open [Generated/Mara.blend](Generated/Mara.blend) or [Generated/Hare.blend](Generated/Hare.blend) in Blender 5.3.1. Select Armature and open the Dope Sheet in Action Editor mode. Choose a new action such as Pace or Spring. Play frames 1 through its final key at 30 fps. Frame 1 and the final key bracket a cycle.
2. Use Save As to create `Art/Motion/Overrides/Mara.blend` or `Art/Motion/Overrides/Hare.blend`. Preserve the armature, hierarchy, scale, action slot, exact case and duration. Give any action you edit a fake user. Keep only the actions you want to override under their original names in that file. Rename or remove the other new actions in the **override copy only**. A full untouched copy with all names will override the whole library. Track the override file in Git.
3. For procedural edits use [strides.py](strides.py) for gait, jump and hare movement, [hands.py](hands.py) for accents and work. These are local rotation keys plus controlled translation at the hips or spine. Root stays fixed. Overrides win by action name after generation. Check sole clearance again on manual edits.
4. Close the game and editor. Run the following in PowerShell at the repository root with Git history including the M1 pin available. The project needs the UE 5.7 Python plugin, MSVC and Blender 5.3.1. Pass `-Blender` and `-Engine` to Assets.ps1 if installed elsewhere.

```powershell
./Tools/Motion/Assets.ps1
$blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe"
& $blender -b --factory-startup --python-exit-code 1 --python Tools/Motion/Wardrobe.py
& $blender -b --factory-startup --python-exit-code 1 --python Tools/Motion/Sections.py
& $blender -b --factory-startup --python-exit-code 1 --python Tools/Motion/InspectPose.py -- --joints
./Tools/Check.ps1
& 'C:/Program Files/Epic Games/UE_5.7/Engine/Build/BatchFiles/Build.bat' GenisisEditor Win64 Development "-Project=$pwd/Genisis.uproject" -WaitMutex -NoHotReloadFromIDE
./Tools/Motion/Record.ps1 -Studies 1,2,4,6,7,8
```

Record needs FFmpeg on PATH and free space for the raw viewport frames. Review the MP4s in Saved/Lake at full and reduced speed. Inspect the same change in ordinary offline play and in a new cook before approval.

## What gets replaced

[Assets.ps1](../../Tools/Motion/Assets.ps1) checks the original Git objects at both ends. [Bake.py](../../Tools/Motion/Bake.py) recreates Generated and the transient FBX files and manifest in Saved/Motion. It opens each protected scene read-only in memory, adds original keys, optionally loads override actions, measures the resulting scene and exports just the selected armature with no leaf bones. One action per file. [Import.py](../../Tools/Motion/Import.py) runs Unreal's legacy animation-only FBX path with no mesh, texture, material or physics import. It checks the imported path, skeleton and duration. Review Saved/Motion/Import.log and `git diff --stat` for unexpected changes.

Runtime packages stay at `/Game/Art/Motion/<Action>` on Mara_Skeleton or Hare_Skeleton. New names require updating the clip loading list in [Playback.inl](../../Source/Genisis/Lakeside/Playback.inl) and the owning motion selector. The generated scene checks permit the named action additions only. Any geometry, weight, skeleton or original clip change needs separate review and fails this path. To undo an override, move its file out of Overrides and rebuild. Keep a working revision of both the override and generated packages before experimenting.

The original rigid boar and bear parts are posed directly in [Quadruped.inl](../../Source/Genisis/Motion/Quadruped.inl). No new Blender skins are involved. See [the review record](../../Evidence/Motion-3.md) for what the measurements can establish.
