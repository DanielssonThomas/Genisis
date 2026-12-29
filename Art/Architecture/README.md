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

### Fitted joint measurements

On the reopened scene at 9417fae, the same Blender 5.3.1 probe measured
the following signed foot / head distances in centimetres. The seated and
detached contact controls and the door and floor controls passed.

| Frame | +Y | −Y |
| --- | --- | --- |
| Croft | −3.706 / −2.476 | −3.785 / −2.609 |
| Lodge | −3.859 / −2.631 | −3.695 / −2.766 |
| Stilt | −3.532 / −2.580 | −3.733 / −2.715 |
| Bough | −3.261 / −1.773 | −3.137 / −1.913 |

BraceExport.py found no differences in the 21 companion mesh snapshots.
The source and reimported FBX each had 784 vertices, 772 faces, no material
slots, a zero pivot and dimensions of 37.558 × 279.772 × 181.563 cm.
Maximum indexed position error was 0.000022 cm. UV and sRGB corner
differences were zero. Workshop.blend grew from 832,933 to 843,713 bytes.
Brace.fbx was 39,676 bytes. Brace.uasset grew from 25,242 to 51,139 bytes.

The fresh UE 5.7.4 editor build imported only Brace. The first read-only
reopen failed because the commandlet had no StaticMeshEditorSubsystem.
That probe also assumed source and render vertex counts would match and
expected 1,512 triangles. The four octagonal caps and 768 quads yield
1,560 triangles. The retry used Geometry Script on LOD0 render data in a
fresh process without reimporting. It reported 2,624 render vertices,
1,560 triangles, one section and one M_WoodPaint slot, with zero warnings
or errors.

The reopened local bounds ran from (−122.803, −139.886, 36.243) to
(−85.245, 139.886, 217.806) cm. No triangle crossed the centre plane.
The inner edges at Y = ±68.885 cm left 22.402 cm on +Y and 22.885 cm
on −Y beyond the Croft jambs. The lowest vertex cleared the 26 cm deck
by 10.243 cm. These measurements cover mesh fit only.

### Regenerate and inspect the repair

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

### Cutaway support

The original cutaway hid the crossbeam and left its upper lashings suspended
over the beds. At bb8819b, shored panel 10 after reload showed a full brace
reaching 217.806 cm beside a 130 cm post. [BraceCut.blend](BraceCut.blend)
keeps the exterior pivot, tapered shafts and six lower cord turns. Its two
flat end-grain faces meet the cut plane at 33 cm of deck height plus 97 cm
of exposed post. This separate presentation mesh represents the same paid
support. Keep the full Brace for exterior views.

Use Blender 5.3.1 and a separate staging checkout of 955053c, which contains
the generator and fitted Workshop but no generated cutaway. Start with an
empty `Saved/M4/FBX` directory. The generator refuses to replace an existing
scene. To check a supplied scene and its matching FBX, skip generation.

```powershell
$cut = "$pwd/Art/Architecture/BraceCut.blend"
& $blender -b --factory-startup --python-exit-code 1 --python Art/Architecture/BraceCut.py
& $blender -b --factory-startup $cut --python-exit-code 1 --python Tools/Construction/BraceCut.py -- --controls
& $blender -b --factory-startup $cut --python-exit-code 1 --python Tools/Construction/BraceCut.py
```

The controls rejected the full brace, a low cut, doorway and deck intrusions,
and a shifted pivot. The reopened scene and FBX matched at 408 vertices,
808 triangles and zero pivot with identical corner UVs and paint. The scene
uses 99,963 bytes, the FBX 26,956 bytes and the Unreal asset 33,233 bytes.

The first Unreal import stopped at `assert files` before importing anything.
With `-UserDir`, the legacy importer looks in that directory's
`Saved/M4/FBX`. Stage only the verified `BraceCut.fbx` there and check its
SHA-256 against the source before running [Import.py](../../Tools/Construction/Import.py).
The isolated retry reported `M4 verified 1` and wrote only `BraceCut.uasset`.

The first read-only reopen probe expected positive Z from a right-handed
cross product. Unreal uses the reverse edge order for its face normals.
A corrected probe in a fresh process confirmed negative raw crosses and
engine normals of +1 on Z for all 12 cap triangles, six per side. The
asset stayed unchanged. LOD0 had 1,360 render vertices, 808 triangles,
one section and one M_WoodPaint slot. No triangle crossed the centre plane.
Minimum absolute Y was 90.362 cm and minimum Z was 36.243 cm. The 130 cm
top becomes 176 cm with the 46 cm Stilt lift. That calculation checks the
assembly transform. Live room and bay placement require separate review.

### Inspect repair states in the editor

Use a fresh Development editor. For each fidelity tier from 0 to 3, start
a separate hidden process with a new run directory under
`Saved/Validation/Brace218/<32 hexadecimal digits>`. Use absolute paths for
the project, user directory, log and output. Pass the flags below after
the project path, substituting the tier and run directory.

```text
-game -windowed -ForceRes -ResX=1280 -ResY=720 -NoLiveCoding -NoSound -NoSplash
-unattended -RenderOffscreen -OfflineLock -UseFixedTimeStep -fps=30 -Lakeside
-LakeField -LakePopulation=1 -LakeRange=3 -BraceStudy -Fidelity=<tier>
-UserDir="<run>/User" -abslog="<run>/Editor.log" -LakeOutput="<run>/Observations"
```

The editor-only study starts with a completed Lodge, damages a support and
uses the builder's two payments. Compare the 16 PNGs per tier for Intact,
Damaged, Shored and Restored, each with Exterior and Cut views from Left
and Right. Severe damage removes the roof. Both repair stages retain a
single visible brace kit. The exterior left view precedes a disk reload
for each repair stage. The other three views follow scene reconstruction.

Require both `Brace reload PASS` entries for phases 2 and 3, slots 0 and 1
in Observations/Checkpoints/Manual, panel receipts 0 through 16 and
`Brace retirement PASS`. Panel 16 checks removal without taking another
picture. Let the same run continue for the raised-room measurements.

The study then sets up a completed Stilt with one sleeping bay and pays
for one repair at each doorway. It records no additional pictures. Require
eight `Stilt sample=` rows, one per room per sample. Bay 0 is the main room
and bay 1 is the extension. Each must show one deck and exactly one support.

| Sample | Main room | Sleeping bay |
| --- | --- | --- |
| 0 | Full | Full |
| 1 | Cut | Full |
| 2 | Full | Full |
| 3 | Full | Cut |

Both the Boards and support pivots must sit 46 cm above that room's local
ground. Expect `topCm` of 263.806 for Brace and 176.000 for BraceCut within
0.01 cm. Require `Stilt retirement PASS submitted=0` after site retirement.
The final `Brace study PASS` must report the requested tier, 16 panels and
zero calls. A clean process exit alone is insufficient.
