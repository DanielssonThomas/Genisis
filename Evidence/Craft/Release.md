# Craft 3D handover for M6

[Cost isolation](#cost-isolation) · [Separate levels](#separate-levels) · [Overview](#overview) · [First discovery](#first-discovery) · [Rebuild](#rebuild) · [Earlier ecology notes](Ecology.md)

This handover accompanies the local branch. It does not update the installed skill. The accepted models, materials, animation clips and editable Blender originals remain authoritative. There are no new characters or rig revisions.

## Cost isolation

Use a frozen, naturally developed world. Keep the camera, light, clock and population fixed. Alternate controlled component omissions with intact endpoint views. Keep such diagnostic results separate from scored play. Compare median GPU times in the same part of each interval and repeat in reverse order. A changed occluder can expose other meshes. Discard a control whose draw count changes unexpectedly. The effects overlap and must not be added.

At seed 44 and t=5,644, two passes hiding the original Fir and Copse batches reduced High overview GPU time by 5.05 and 5.16 ms on the reference PC. Together 16,767 instances reused just two single-level meshes. Hiding the other landmark batches gave 3.57 and 3.61 ms. Hiding wildlife gave at most 0.12 ms positive difference across three views, with variation larger than that at maximum. This evidence supports distant scenery work. It does not justify risk to the accepted fur, limbs or skeletons. Wildlife remains single-level. Account for indirect drawing before interpreting RHI primitive counts as a geometry budget.

## Separate levels

[Source woodland](../../Art/Lakeside/woodland.py) and [leaf forms](../../Art/Lakeside/leaves.py) are editable sources. The approved assets under /Game/Art/Lakeside are the direct inputs. [Distance.py](../../Tools/Release/Distance.py) duplicates a single-slot static asset into /Game/Art/Distance and uses the installed Unreal reducer. Only names listed under Genisis.Rendering in [DefaultGame.ini](../../Config/DefaultGame.ini) enter this path. [PlantBatch](../../Source/Genisis/Lakeside/Shore.inl) binds the resulting mesh. Existing wood material remapping, instance placement, culling, stocks, selection IDs and suppression during construction stay with their original owners.

Keep LOD0 intact. Below screen fractions .044, .020 and .009 target 48%, 21% and 9.5% triangles. These fractions apply to scene projection, independently of simulation and user view range. Open the saved objects again to read actual render data.

| Asset | Base | Level 1 | Level 2 | Level 3 |
|---|---:|---:|---:|---:|
| Copse | 1,494 | 718 | 314 | 142 |
| Fir | 1,130 | 542 | 238 | 108 |
| Thicket | 2,248 | 1,080 | 473 | 214 |
| Ledge | 3,568 | 1,712 | 750 | 338 |
| Log | 5,116 | 2,456 | 1,074 | 486 |
| Sedge | 576 | 277 | 121 | 64 |

First compare one derivative at native resolution. In the source test, Copse alone moved median GPU time from 10.90 to 8.71 ms at Day maximum. Six assets brought it to 4.73 ms before the atmospheric pass. Street was pixel-identical and the full overview SSIM was 0.9932. These are isolated Editor measurements. Use the private review for final packaged timing. A similarity score can hide a missing small object. Inspect the crowns, trunks and loose stock, repeat hover and cycling at Low, and play both directions of the zoom.

## Overview

[Surface](../../Source/Genisis/Environment/Surface.inl) emits the original triangles, independent corner normals, UVs and vertex colours. Cache two adjoining sample rows, reserve the mesh and suspend secondary indices while appending. Stop evaluating local wear when its blend weight is zero. Keep the simulation terrain untouched.

[Vista](../../Source/Genisis/Environment/Vista.inl) encodes elevation, rock, canopy and wetness with the channel in a 224-square transient texture. [The shader](../../Tools/Release/Vista.hlsl) shades ridges and keeps atmosphere anchored to the ground during tilted movement. Use exact integer lattice offsets for noise. Fractional offsets inside a high-gain hash produced angular seams in the first test. Fade the effect out before street scale and keep the existing exploration mask and selection outlines last. The label is a HUD annotation without a hit surface. Check H to separate the scene from the display. Compare a revealed centre, dark storm, diagonal corner and full round trip. The outer-field check catches a nearly uniform backdrop only.

## First discovery

[Wildlife loading](../../Source/Genisis/Environment/WildlifeLoad.inl) lets the player bind visible animals on frame one, and streams the unseen species with a retained handle. Keep the hare on its existing path and omit the absent DeerRush. Check warmup separately from play. In the source check, t=5,797 and 5,842 originally triggered two batches of 19 synchronous signals. Verify after garbage collection and when adding new species or clips. Do not solve an asset stall by showing a different animal.

## Rebuild

Use a clean disposable worktree and the machine lock. Build GenisisEditor as in [the release notes](../Release.md). Use the full Editor Python startup path because the static mesh subsystem can be missing in a commandlet.

```powershell
$editor='C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
& $editor "$pwd/Genisis.uproject" "-ExecutePythonScript=$pwd/Tools/Release/Distance.py" -BuildDistance -NullRHI -NoLiveCoding -Unattended -NoP4 -NoSound -NoSplash -NoAnalytics
& $editor "$pwd/Genisis.uproject" "-ExecutePythonScript=$pwd/Tools/Release/Vista.py" -NullRHI -NoLiveCoding -Unattended -NoP4 -NoSound -NoSplash -NoAnalytics
./Tools/Check.ps1 -DistanceMeshes
```

Only generated M6 assets are writable during regeneration. The static check reopens them, checks LOD0 vertex and triangle counts, material, section counts, descending triangle totals and screen sizes. Verify actual shader compilation in a rendered game and a fresh cook. To isolate changes, use 28ba8ed before derivatives or 475fc2b with distance geometry before the atmospheric pass. Keep the original paths and protection manifests intact.
