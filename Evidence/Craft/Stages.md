# Mara clothing pilot · #51 AC4

This offline editor study compares the approved Mara with one late fit in each season. Play, scheduling, age, admission limits and persistence have no new state. The study does not select variants from world events.

## Reproduce

Use the [shared heavy work procedure](../Ecology.md#reproduction) for each job, one at a time. Use PowerShell 7 from the project root and a fresh Editor build. The settings assume Blender 5.3.1, the Windows x64 UE 5.7 installation and the FBX switches in the [cast trial](../../Tools/Lakeside/Assets.ps1).

1. The editable sources are [summer](../../Art/Lakeside/Stages/MaraLate.blend) and [winter](../../Art/Lakeside/Stages/MaraWinterLate.blend). To regenerate, preserve any manual edits first. Run the command below. It reads the pinned Mara scenes and writes only the two Stages scenes. The tunic front, hem, belt, clasp, necklace and pendant follow the same rest rig as Mara.

   ```powershell
   & "$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe" -b --factory-startup --python-exit-code 1 --python Tools/Lakeside/Stages/Fit.py
   ```

2. Run `./Tools/Check.ps1` with that Blender installed. The stage test reopens both scenes and compares the hierarchy, rest matrices, keyframes, sampled poses, weights and paint to the protected originals. It checks garment projection and cord placement, then samples Idle, Walk, Pace, Burden and Reach using the shared actions. The arm test checks the front garment faces touching the 55–99 cm band, excluding original shoulder joins.
3. Build GenisisEditor from this source, then run [Trial.ps1](../../Tools/Lakeside/Stages/Trial.ps1). The script creates a unique disposable project under `Saved/Stages`. It exports the saved bodies and cords into the trial, imports only to its `/Game/Art/Stages` folder, closes the editor, reopens and checks the four skins. The third process runs the offline editor game. Logs are `Import.log`, `Reopen.log` and `Views.log`. Keep the trial available for reviewers. The checkout needs no new runtime packages. Discarding the disposable project removes the trial assets.

## Matched review

The editor-only `-LakeStages` switch requires the offline Lakeside review and `-LakeOutput` in the disposable project. It pauses the clearing and samples the original shared sequences directly on the same actor. These are fixed phases without motion blending, hand props or gameplay selection. The camera centres on Mara with the HUD hidden. Compare `Base` with `Late` for the same pose and season in `Views`.

| Frames | Clip and phase | Camera yaw | Zoom and tilt |
|---|---|---|---|
| 00 | Idle .32 | −12° | Follow 46 / 35° |
| 01, 02 | Pace .16 and .66 | 31°, −48° | Follow 46 / 35° |
| 03 | Reach .72 | −12° | Detail 75 / 17° |
| 04 | Burden .45 | 31° | Detail 75 / 17° |
| 05 | Idle .32 | 168° | Detail 75 / 17° |

On the isolated UE 5.7 import, FBX reported mismatched relative bind matrices and rebuilt all four poses. The [historical baseline trial](../M1-Recovery.md) recorded that warning too. A separate process reopened all four packages with the original Mara skeleton and M_Paint. All 24 editor samples reported 17 bones, HandR and a cord following the body. The graphics invariant stayed at `00fce0e0`. Blender evaluated 317 frames per outfit with finite positions, rigid joint transforms and no arm overlap in the tested front panel.

In the first trial the pendant hung forward of the winter cloth. The second aligned it to the upper panel. The late silhouette is most apparent in the angled idle and side stride. The small blue notch at the winter cuff in Burden also appears in the baseline. This review covers the clothed pilot only. Live transitions, walking contact on terrain, carried objects, save reload, all-tier cost and ordered-stage recognition need separate checks.
