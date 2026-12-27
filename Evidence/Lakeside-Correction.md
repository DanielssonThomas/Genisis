# Lakeside correction · Milestone 1.5

[Open the local review](../Saved/Lake/Correction.html) · [Blender sources](../Art/Lakeside/README.md) · [Previous review](Lakeside-Art.md)

The goal is for players to identify settlers from posture and silhouette at the fireside, read a gesture from the side, and zoom out without seeing a repeated world tile. The original two-panel illustration is the visual target. Artistic approval is pending. Milestone 2 remains closed.

## Recovery

Before changing the assets I saved the working tree, including untracked project files, on local branch `checkpoint/art-1.5` at `e242af8d679963100503836d4278cb013b298701`. The unfiltered file archive is [worktree.tar](../Saved/Lake/Checkpoint15/worktree.tar) with [manifest](../Saved/Lake/Checkpoint15/manifest.txt). SHA-256 is `12B384C23FA95C93C6F60AD8635F4A8C1DB7F655B522E94B87FB5006B768D8EE`. Use a separate checkout for inspection. Keep the current tree and saves intact.

```powershell
git worktree add --detach ../Genisis-pre-correction checkpoint/art-1.5
git worktree add --detach ../Genisis-M1-assets a42bc4d
```

## Diagnosis

I inspected the wide shot from 00:41 through 00:47 of the [submitted film](../Saved/Lake/Genisis-Art15.mp4). The former regional mask combined an east-west sine at 0.018 radians per metre with a north-south cosine at 0.023. Their approximate repeat lengths are 349 and 273 metres. They controlled ridges, marshes and where forest was eligible. The height field used the same ridge term. The channel combined three more fixed frequencies.

* The [old portable map](../Saved/Lake/Land731old.png) already has a grid in the first two panels. The third panel samples actual collidable trunks. Regional exclusions propagate to this layer.
* Grove reused the regional frequencies for ground colour. Its older distant tree groups added periodic density changes and identical spiral offsets. Ground texture grain fades with derivatives at distance. The repeated geography exists before that shader runs.
* Atlas uses the ordinary settlement generator and a fully revealed chart for the survey. The comparison includes a ground-only pass, an unlit pass and a closer overhead sample. This separates material colour, forest coverage and distance sampling. The ordinary Field capture keeps the normal chart and fog.
* Terrain now samples seeded, warped elevation, drainage, mineral exposure, wetness and canopy cover. The channel is still a single east-to-west coordinate function, with a falling water plane toward increasing x, a protected starting bank and irregular bends. This is a stylized valley model. It does not simulate erosion or a branching river network.
* The portable offset test compares each region label with samples 349 m east and 273 m south inside the same map. It measures the old pattern. Large areas of continuous forest can still agree by chance. [Full counts](../Saved/Lake/geography.txt) use a 500 × 500 lattice per world.

## Owners and compatibility

Watershed and Movement own deterministic terrain, tree positions, ford eligibility and traversal. Journal records generator version 1 in schema 17. Previous schemas restore generator 0 and keep it through resaves, so the former geography remains in old games. Older executables cannot read schema 17. Back up player saves before opening them in an older build. The automatic storage check uses its own test path.

Grove samples the same landform for the visible banks and vegetation. Settler proportions derive from world seed and persistent person ID without advancing simulation randomness. Height scales foot travel. The existing clothing and activity selection rules still apply. The sculpted sets do not replace the existing task-specific presentation for building, carrying, sleeping and tactical states. No provider, network request, new progression rule or save field for appearance is needed.

## Comparison protocol

Build GenisisEditor from the current source, then run these commands from the project root. Regenerating assets is optional if the current content is already present. The first command overwrites generated source and content files.

```powershell
.\Tools\Lakeside\Assets.ps1 -Family all
.\Tools\Check.ps1
Intermediate\WatershedTest.exe --maps
.\Tools\Lakeside\Compare.ps1 -Modes Proof,Garden,Field,Atlas,Film,Hare
foreach($s in 473,882,97,1907){.\Tools\Lakeside\Capture.ps1 -Mode Atlas -Seed $s -Label "Final$s"}
foreach($m in 'Stills','Garden','Field','Identity','Orbit','Zoom','FieldRun','Bench','FieldBench'){.\Tools\Lakeside\Capture.ps1 -Mode $m -Label Correct}
```

Compare.ps1 copies the freshly built editor module, content and project settings to isolated projects under Saved/Lake/Controls. It selects the actor meshes from the published M1 assets, the rejected checkpoint or the working tree. Proof, Garden and Field share the same rejected-pose tracks, environment, material masters and cameras. Proof freezes Indicate and Hesitate at 42 percent. The artist's concept has its own composition. The matched motion runs use each version's own animation sequences and the same playback driver. The two older atlas controls both use generator 0. The historical captures are shown separately to preserve the original lighting and camera context.

The comparison is local. The original published asset branch remains unchanged. To regenerate the review page, keep the supplied concept as Saved/Lake/Art15Concept.png alongside the prior review material. Run the tier 0, 1 and 2 Field captures with labels Correct0, Correct1 and Correct2. Run the Correct Fit, Winter and Live cases, then the CookedCorrection Stills, Field and Identity cases using the packaged executable. Write the seven Measure.py runs to Saved/Lake/Performance.txt, save the current Exchange.py output as Saved/Lake/ExchangeTest.txt, and run Tools/Lakeside/Review.py with Python 3 and FFmpeg on PATH. It checks matching camera logs and all local media links before writing the page.

## Review observations

* The swept hair reads as a single mass in profile. The sleeve cap descends into the upper arm, and the fingers are retained. The beard is closer to the jaw, although the lower edge remains more rounded than the drawing. Finn's forearms cross lower than the concept.
* The four paired shape studies use the same material, hair, camera and pose on each character. The ordinary settlement chooses seven values independently of dye. The hair, cheek and nose cast sharper shadows in direct sunlight than in the reference.
* Mara's offering hand briefly crosses the projected edge of Finn's left sleeve. The two-person fixture samples 111 steps with arm triangles transformed to clearing coordinates. It checks possible intersections at thirteen relative height offsets from −6 to +6 cm for steps whose Y extents overlap. The limb fixtures also test the upper envelope of the body and hand controls. They do not prove clearance for every combination of appearance and transition.
* The old terrain signal is visible with the instance batches hidden and in the unlit view. The new worlds show different connected ridge, forest and marsh shapes. The outer edge of the unexplored chart still shows the existing polygonal fog in the ordinary camp. The map survey is fully revealed for inspection.
* The zoom fixture samples 361 frames. Peak excess luma change is 0.339 at frame 46 against a limit of 1.0.

## Measured performance

One source-editor run per case with the RTX 4070 SUPER at 1920 × 1080. The capture waits ten seconds and measures twenty seconds. All cases recorded zero decision-provider calls. The rejected builds are historical measurements. Background load can differ. The measurements show a small frame cost for the additional detail. The largest spikes occurred in settlement play.

| Scene | Tier | Version | Median ms | p95 ms | p99 ms | Maximum ms |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| Clearing | 3 | Rejected | 4.124 | 5.065 | 5.437 | 6.498 |
| Clearing | 3 | Candidate | 4.287 | 5.566 | 6.098 | 7.345 |
| Camp | 2 | Rejected | 3.101 | 3.964 | 4.338 | 21.104 |
| Camp | 0 | Candidate | 2.564 | 4.040 | 5.243 | 33.299 |
| Camp | 1 | Candidate | 2.812 | 3.975 | 4.589 | 29.888 |
| Camp | 2 | Candidate | 3.128 | 4.338 | 4.901 | 27.372 |
| Camp | 3 | Candidate | 3.926 | 5.147 | 5.700 | 27.981 |

[Per-thread and GPU timing](../Saved/Lake/Performance.txt) includes adapter-wide memory sampling. That reading covers other applications, so it cannot isolate game memory. The achieved ratio counts changes in the village clock, which pauses during dialogue.

## Verification

* Tools/Check.ps1 passed the portable fixtures, including schema-16 recovery, resave, generator range rejection, identical trunk positions, five seeded terrain surveys and 150 deterministic shape profiles. Replay was compiled. No external replay input was supplied.
* The 5.3.1 Blender build reopened nine editable sources, checked 18 deformed-surface cases and verified the planted stride. UE 5.7 imported 36 items and validated ten bind poses. The independent two-person check passed.
* The source and newly packaged Win64 Development runs passed clearing selection and disk reload. The ordinary settlement and shape study were also exercised in both builds. StorageCheck reported zero provider calls. No existing player saves were used for the tests.
* Full review media include 35 matched camera records per version and ten 30 fps clips. The real-time conversation had zero repeated capture samples. The separate synchronized clips use a fixed time step for comparisons.
* Artistic review and permission to proceed remain outstanding. These checks cover one Windows machine. Performance on other hardware, every seed, every animation transition and all historical saves is untested.
