# Architecture workshop

The working scene is [Workshop.blend](Workshop.blend). In Blender 5.3.1, isolate one family in the Outliner. All 22 editable meshes share the assembly origin. They overlap deliberately when every object is visible. Use Sill or Piles, Boards, and one matching Frame, Wall and Roof. Bough is the single-pitch study. Croft, Lodge and Stilt have successive gable rises. Lift Boards and the Stilt upper assembly by 46 cm on Piles. Survey, Bed, Brace, Damage and the three stock components have independent visibility. Open a copy for manual edits. Generation replaces this feature's scene, FBX intermediates and imported packages.

## Reproduction

Run in a separate clean checkout with UE 5.7.4 and Blender 5.3.1 installed as in the repository. Keep the approved environment, materials and animation files from the same commit. Use a fresh Saved/M4/FBX directory. From the project root in PowerShell, run these separately.

```powershell
./Tools/Construction/Exclusive.ps1 editor { Build-Editor }
./Tools/Construction/Exclusive.ps1 original { ./Tools/Construction/Assets.ps1 }
./Tools/Construction/Exclusive.ps1 repeat { ./Tools/Construction/Assets.ps1 -Reimport }
./Tools/Construction/Exclusive.ps1 proof { ./Tools/Construction/Capture.ps1 atlas ConstructionAtlas }
./Tools/Lakeside/Baseline.ps1
```

[Workshop.py](Workshop.py) uses original lofts, rounded board sections, independent module-name seeds ending in 473 and corner colours. Blender units represent centimetres. The entrance faces local −X, Z up. Export one mesh per FBX with scale units, −Y forward and Z up, face smoothing, sRGB colours and no animation. The generator saves, reopens and checks the mesh attributes and finite positions. The [importer](../../Tools/Construction/Import.py) runs the legacy FBX path in that process only. It imports static meshes without collision or generated material assets. Slot zero reads the existing M_WoodPaint. No edits to that material are needed. It verifies paths, slots, survey height and the asymmetric Bough frame bounds. A fresh game loads the serialized mesh and displays its colour. The checks do not prove every vertex identical across FBX implementations.

## Recovery

Initial Bough round trip is at dbdc1c5. The full assembly is at 634dcc9. For recovery create another worktree from the desired commit. Preserve local edits and compare Art/Architecture, Content/Art/Architecture, Tools/Construction and the Grove module bindings together. FBX files are generated under Saved/M4 and are expendable after reimport. Never run the cast or woodland generators as part of this procedure.

## Craft 3D handover index

| ID | Symptom or goal | Lesson |
|---|---|---|
| A1 | Modular assemblies | [General technique](#general-technique) |
| A2 | Apparent missing support | [Camera diagnosis](#camera-diagnosis) |
| G4 | Tilted woodland camera | [Genisis treatment](#genisis-treatment) |
| G5 | Vegetation crossing a floor | [Construction clearance](#construction-clearance) |

### General technique

Carry a common pivot through a small end-to-end assembly before building variants. Author long members as tapered rings with softened caps, and reserve contrasting end grain for cuts. Seed each module independently. A single mesh for a frame can include its lashings and braces. Keep independently placed inventory units separate. Check the same asymmetric member in the source, imported bounds and four runtime views.

### Camera diagnosis

Inspect the projection before changing a mesh. The first close orbit cut off the eaves and lower posts in Saved/M4/model/View0.png. The early gallery clipped the raised ridge and the stock at the bottom edge. Compare the entire lot at a wider view and adjust the target height before reshaping the roof. Look at all four directions to distinguish a crop from a gap. The early inspector capture also caught a panel still sliding into view. Capture its settled state.

### Genisis treatment

The accepted cast and object concept sheet guide the scale and low-frequency colour choices. Try warm honey cuts, a dark joint under the eave, teal lintels and broad weatherboard courses. The Bough silhouette leans away from its opening. Read the gable and front gap at village distance before looking at small ties. The reviewer's artistic decision remains open.

### Construction clearance

A shrub remained on the far edge of Oscar's floor in Saved/M4/scout/Frame0320.png. The static scatter used provisional lot coordinates. Test the final claim separately. Grove now conceals only decorative shrubs in the prepared footprint and restores their transforms after retirement. Camera occlusion must skip these temporarily cleared shrubs. Compare the opening and flooring frames in Saved/M4/tour. Trees and inventories retain their original identities.

## Repair brace

The repair uses the existing floor origin and room visibility rule. The foot
bears against the front post. The head reaches the front crossbeam on all four
frames, including the open Bough without a jamb. Three cord turns enclose
each joint. The two sides remain one mesh. Restoration can retain braces
after temporary cover ends. See Construction/Restoration.inl for the fitted
count and Construction/Architecture.inl for rendering.

On the original scene at 45da58c, the signed distance from the closest
sampled cap point to the intended support was positive on both sides.
Measurements from BraceFit.py are in local centimetres, foot / head.

| Frame | +Y | −Y |
| --- | --- | --- |
| Croft | 3.609 / 5.595 | 4.193 / 6.426 |
| Lodge | 3.633 / 6.246 | 3.571 / 5.983 |
| Stilt | 3.844 / 5.853 | 4.124 / 6.296 |
| Bough | 4.628 / 38.926 | 5.074 / 38.820 |

Original door margins were 2.040 and 2.523 cm respectively. Both sides
cleared the deck plane by 0.423 cm. The probe samples each cap centre and
perimeter vertices. A negative sample indicates overlap with the timber.
This test does not establish fastening readability or interior path clearance.

For a Brace-only update use Blender 5.3.1 on a clean copy. Set $blender to
the executable and $original to the absolute path of a separate unchanged
Workshop.blend from 45da58c. Run each line separately at the project root.
The first command replaces the scene and exports only Saved/M4/FBX/Brace.fbx.
Skip it to inspect a supplied source and matching export. The final command
compares companion meshes and reimports the FBX in memory. Keep other FBX
files outside the import directory for a single-asset Unreal import.

```powershell
$scene = "$pwd/Art/Architecture/Workshop.blend"
& $blender -b --factory-startup $scene --python-exit-code 1 --python Art/Architecture/Workshop.py -- --brace-only
& $blender -b --factory-startup $scene --python-exit-code 1 --python Tools/Construction/BraceFit.py -- --controls
& $blender -b --factory-startup $scene --python-exit-code 1 --python Tools/Construction/BraceFit.py
& $blender -b --factory-startup $scene --python-exit-code 1 --python Tools/Construction/BraceExport.py -- $original
```
