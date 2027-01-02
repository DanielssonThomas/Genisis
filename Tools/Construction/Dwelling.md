# Occupied dwelling survey • #217

Use a fresh editor game for each baseline. Keep raw meshes and PNGs in Saved. The
private reference images are outside this procedure. In PowerShell 7 from the
worktree root, the designated verifier runs the calibration before the real scene.

Use one machine lock. When already in a lock job with `$engine` and `$project`
in scope, run only the indented body. The survey inherits both paths.

    ./Tools/Construction/Exclusive.ps1 House217 {
        & "$engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe" -B Tools/Construction/DwellingTest.py
        if($LASTEXITCODE){throw 'Survey calibration failed'}
        Build-Editor
        ./Tools/Construction/Dwelling.ps1 -Label House217A
    }

Choose a fresh label for every attempt. Run Tools/Check.ps1 and the existing
Tools/Integration/Gates.ps1 -Checks Interior separately under the integration
owner's machine lock. Keep the interior replay and gate result with the study.
To regenerate just the report, use the same engine path and the retained directory.

    & "$engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe" -B Tools/Construction/Dwelling.py Saved/Validation/House217A

The editor command is available in WITH_EDITOR builds. It requires an offline
editor game, the two survey arguments and an unused output directory. It changes
the disposable in-memory survey world and terminates that process. The fresh
game uses the normal game mode, Grove, HUD, input path, follow camera and room
queries. No save slot, model, construction data, household rules, shipping
controls or asset dimensions are changed. This records a baseline, so retain
positive intersections even when all capture checks succeed. Calibration tests
use invented panels at seed 731. A successful calibration alone says nothing
about a real building.

## Geometry and addresses

Each subdirectory identifies the design and room. All four main plans and
the two legal sleeping bays are exercised, with quarter turns 0 through 3.
The bay keeps slot 0 as owner and slot 1 as assigned visitor. Roll, rack and
hearth are installed on the host. A lean shelter has no legal bay. The chosen
site is in simulation metres. The remaining coordinates are centimetres from
the selected room's ground centre plus the Room.h deck datum. X increases
inward, Y right, Z up. To reconstruct portable XY in metres, use
`host.project.local(room.center(s), -X/100, Y/100)`. The observer inverse
transforms actual world coordinates through the room yaw. Retain the seed,
orientation, room and actor IDs even for neighboring actors outside the shell.

- `anchors.csv` records seed, owner slot, bay flag, orientation, physical
  places, portable centre, deck elevation above terrain, first bed side,
  door and fitting positions. Subsequent lines come from FHomeRoom::bedSide.
  Room.h uses the occupancy queries in Construction/Integrity.inl to assign
  shelter and membership. It queries declared places independently of occupancy.
  Storm's sleep arrival uses Project::entry. Grove maps the navigation point to
  the assigned bed and can interpolate between them. The 117 cm stake limit and
  grade-relative deck datum describe the current presentation.
- `shell.csv` captures the submitted closed room. `inside.csv` captures the
  cutaway on the paused world. Each row has a component role or asset name and
  three transformed LOD0 corners. `load.csv` and `tool.csv` use the submitted
  timber and axe batches from Grove and Motion/Settler.inl. Transient rack,
  timber and axe identification uses the source meshes' local extents. Review
  those filters after an art change. A missing prop produces a capture gap.
  The main room owns the exterior rack. An installed transfer service uses the
  door address in Furnishings/Services.inl. No dedicated workbench is submitted
  by this fixture. A bench dimension remains unknown.
- The script groups faces by shared corner. Procedural bed boards, pillows,
  hearth stones and facade posts are classified by measured extent and position
  from Interiors/Floor.inl and the Workshop kit. Inspect unclassified pieces in
  the raw shell before using a new kit. Beds, rolls, pillars and rack timbers
  retain independent extents in `limits`. `floor` is the actual boards' envelope.
  The floor estimate samples the upper 6 cm of the boards on a 5 cm grid.
  Occupied horizontal boxes from 1 to 170 cm reduce the available-area estimate.
  The interior and assembled shell are superimposed for a physical comparison,
  including the shell that the camera temporarily hides. Floor area and possible
  obstruction reports are conservative approximations.
- `door_cm` and `furnished_cm` contain symmetric approach width then centre-line
  headroom, relative to deck. The sample window covers X from −180 to −76,
  width from 1 to 140 cm above deck, including the exterior rack on the
  furnished approach. Null marks a missing limiting surface. Individual piece
  extents, distance to entry by axis and overhead samples are in `clearances`.
  The `opening_cm` value on one piece describes its effect on that same approach.
  A candidate diameter for turning is the measured XY box diagonal at each
  sampled pose, assuming rotation about the box centre. The two-body estimate
  sums lateral spans at simultaneous samples. Neither assumption grants movement.

## Retained first-run findings

Keep House217C as a separate incomplete baseline. Reproduce the original timer and
analysis with 4f10ae7 and its retained raw directory. Keep a fresh label for the
revised run. Seed 731 started at fatigue .85. In all six captures the resident
changed from Walk at frame 192 to Rest at 196 while the portable root stayed at
X = −244 cm through frame 228. Fireside.inl interrupts walks when lowReserves
is reached (.73 at this revision). The staged exit showed a return from bed to
the threshold even though the next walk failed. The revised fixture seeds .50
fatigue before the sleep approach, then uses the same sleep, reload and departure
controls. An unchanged navigation point still fails the gate.

House217C carried a real timber pole at 279. At 307 the visitor had a Build
intent but the tool batch was empty in all six captures. In lodge-main the
rendered root moved from (−238.305, 21.875) at 279 to (−145.965, 81.840) at 307.
Motion/Settler.inl suppresses a stroke while Grove still interpolates the
walker toward the work stance. The survey now settles that staged root before
sampling the live stroke. The equipment gate requires triangles for both props.

House217C lodge-main at 263 had exchanged portable positions (+109.549 and
−72.547 cm lateral) while the rendered roots had just exchanged order
(+16.387 and +15.829 cm respectively, only .558 cm apart laterally). Inspect both
per-slot coordinates in poses.csv. The new timer retains the second complete
interpolation through 293 and reports the two orders independently. An order
swap alone cannot prove two bodies cleared each other.

Both bays submitted a central bed board with X from −94 to +40, Y to ±39 and
Z from +8 to +20 cm. The original furnished approach window ends at X = −76,
so the bed projects 18 cm into that window. Its underside accounts for the
measured 0 cm centred width and 8 cm headroom. Keep this finding alongside
the measured 80 × 146.135 cm shell. The additional threshold_cm section stops
at X = −96, before the bed. The measured LOD0 board high point on all six
shells was −7 cm relative to the nominal deck. Interiors/Room.h references the
Workshop floorboard radius while the submitted vertices establish the actual
offset. No deck height is adjusted in the study.

## House217D measured baseline

The retained study at 59a2b73 produced six numeric reports. Inspect
`Saved/House217D-run.txt` and `Saved/Validation/House217D/rooms.json`. Use the
room key in that file to find the corresponding subdirectory, including
`poses.csv`, `anchors.csv`, `shell.csv`, `inside.csv`, `load.csv`, `tool.csv`,
`skin-<frame>-<slot>.xyz` and `.tri`. Seed 731, resident 1 = host (slot 0),
resident 2 = visitor (slot 1). Coordinates below use the sampled room frame.
The JSON keeps the exact point, faces, part number, room, resident, clip,
location, frame and second. Share only aggregate measurements externally.

| Room | Envelope findings | Strict witnesses by timer frame | Lateral order exchanged |
| --- | ---: | --- | --- |
| bough-main | 448 | 165 × 1 | No |
| byre-main | 455 | 84 × 6, 165 × 7, 337 × 1 | Yes |
| lodge-main | 634 | 84 × 8, 165 × 9, 337 × 17 | No |
| lodge-bay | 208 | 165 × 1, 337 × 20 | Yes |
| stilt-main | 564 | 84 × 8, 165 × 9 | Yes |
| stilt-bay | 158 | 165 × 1 | Yes |

Of 2,467 envelope findings, many describe the same moving actor near multiple
pieces. Count the 88 strict witnesses separately. Each records one crossing
per sampled subject and obstacle piece. The cutaway can hide an assembled
wall. These counts cannot estimate the number of real-time collisions.

- At second 3, frame 84, Finn's sleep transition pierced posts and walls
  in byre, lodge and stilt main rooms. LodgeWall.54 intersects at approximately
  (−91.19, −77.78, 144.00) cm. At second 5, frame 165, main sleepers crossed
  the assembled frames in every family and walls in byre, lodge and stilt.
  BoughFrame.20 crosses at (−101.1, −68.0, 165.3). Bed support contact needs
  separate review. Both bay sleepers intersect a pillow at 165 without an
  observed bay wall crossing at that sample.
- At second 9, frame 337, the staged axe crossed the lodge post and walls in
  the main and bay rooms. The post witnesses were near (−88.1, 124.3, 41.4)
  and (−88.1, 124.2, 48.6) cm. The evaluated scene combines the assembled
  shell with cutaway fittings. Inspect each obstacle in its submitted state.
  In byre-main the two resident skins crossed at (−224.03, 56.63, 50.41)
  during the equipment comparison. This was outside the passing trial.
- All six cases had zero strict crossings at departure 208, passing 251 and
  delivery 309. No sampled timber crossing appeared. The two actors exchanged
  order in four cases by 293. The other two retain their original order.
  Navigation and displayed order agreed at that endpoint. A sampled gap
  cannot establish a clear continuous passage.

All six recorded a rendered bed assignment, negative offline approach and
departure deltas, stable pause and reload, a submitted pole and axe. The
contact sheet at `Intermediate/House217D-contact-sheet.png` shows why these
captures fail visual review. The closed roof dominates the exterior views.
Preserve the raw D directory. Use a fresh label for the camera revision.
Follow and cutaway keep the HUD camera. For the exterior sequence the editor
survey switches to a separate camera in the selected room's coordinates,
aimed at the approach from outside the opening. It restores the prior camera
before replacing the fixture. Verify both walkers and the held props against
the new pictures before accepting the visual handoff.

## Supplemental exterior views

The House217E contact sheet shows leaves blocking the byre-main and lodge-main
approaches. Keep E and its ordinary camera. For one additional run in the same
machine lock after rebuilding the editor, use a fresh label.

    ./Tools/Construction/Dwelling.ps1 -Label House217F -Overhead

This repeats all six rooms and the same checks. Only the four exterior shots
in those two main rooms use a steeper camera. Compare exit against the samples
at 220 and 224. In E the visitor stands at (−460, 250) cm in byre-main and
sleeps at (−30, 500) cm in lodge-main. The closed bay roof can hide the sleeper
even when the bay fits in the frame. Check the departing resident separately.

At 229 the camera turns toward the shared approach. Inspect both residents
from head to foot at passing, load and tool. Compare the pole and axe with
the corresponding triangles at 309 and 337. Record remaining obstructions
or overlaps, including the byre-main body crossing. The camera leaves foliage,
roofs and the HUD intact. Omit `-Overhead` for the original E route.

## Reverse passing view

House217F still hides the legs in byre-main and the walkers in lodge-main.
Keep E and F. For a separate run under the same lock after rebuilding, use

    ./Tools/Construction/Dwelling.ps1 -Label House217G -Reverse

Use only one camera switch per run. Reverse starts with E, looks outward from
below the eave at 229 in those two rooms and restores E at 294. Compare only
the new passing views against the frame 251 poses. Other shots retain E.

These are projected bounds in pixels for House217F's two `skin-251-*.xyz`
files per room, using a 1920 × 1080 perspective view and horizontal FOV.
For each vertex relative to the eye, divide the right and up components by
forward depth and multiply by 960 / tan(FOV / 2). Add the right offset to
960 and subtract the up offset from 540. Bounds round outward.

| Room | Eye → aim in deck cm | FOV | Finn X / Y | Mara X / Y |
| --- | --- | --- | --- | --- |
| byre-main | (−155, 40, 52) → (−305, 40, 45) | 118° | 959–1291 / 146–962 | 631–922 / 106–883 |
| lodge-main | (−155, −105, 62) → (−285, 25, 48) | 112° | 941–1304 / 176–956 | 640–922 / 214–920 |

Both eyes are outside the front frame (minimum X −147 cm) and below the
roof (minimum Z 139.36 cm across both rooms). The nearest body depths are
about 118 and 136 cm respectively. The shell export omits trees and terrain.

### House217G results

At `3b9be0d` all eight calibration controls passed, the editor build succeeded
and all six rooms passed the measurement checks. The total stayed at 2,467
candidate envelope findings. See `Intermediate/House217G-calibration.txt`,
`Intermediate/House217G-build.txt` and `Intermediate/House217G-survey.txt`.

Both walkers fit in each original 1920 × 1080 frame at 251. Review
`Saved/Validation/House217G/<room>/passing.png` alongside `poses.csv`.

| Room | Visible at 251 | Lateral order by 293 |
| --- | --- | --- |
| byre-main | Both walkers are distinct. Grass and low plants partly cover their feet. | Both navigation points and rendered roots exchanged order. |
| lodge-main | Hanging leaves obscure much of Mara’s face and the inner edges of both silhouettes. | Navigation points and rendered roots retained their original order. |

G supplements the obstructed E and F views. Use the measured paths for
movement and the sampled triangles for contact. The images alone cannot
establish continuous clearance or resolve the hidden portions of either pose.

## Reading the evidence

Seed 731 starts two summer adults with distinct rigs in an offline settled
world. Each room uses fresh controls. The 30 Hz timer samples the last submitted
pose before the next HUD update. Trace frames index the survey timer. Simulation
seconds come directly from Storm. Room-local positions, rig, task, action,
load, sleeping owner and bay, actor slot and persistent ID, ground navigation
point, presentation root and LOD0 skinned bounds are preserved in `poses.csv`.
`rooms.json` retains both people. The rendered root is Grove::Character less
its presentation offset. Geometry uses the sampled clip, CPU skin weights,
outfit and component transform. No collision queries are involved.

| Frames | Source and visual checks |
| --- | --- |
| 10–146 | Outside shell, then follow via F. Sleep intent and starting approach are seeded. Offline Storm steps own travel and bed assignment. Compare navigation to rendered root during the transition. |
| 150–186 | Compare follow, paused cutaway and reload images at the same simulation second. Inspect the selected resident, room boundary and bed position. Snapshot bytes must round trip and the sampled root and body bounds must agree. |
| 191–228 | Release follow. Provide a walk destination beyond the approach and advance offline. Compare world and drawn movement. Check the exit image and reassembled roof. |
| 230–293 | Stage two residents on opposite sides outside the entrance and assign opposing destinations. Two real offline steps determine their traversal. Report whether lateral order changed and retain actor findings even if they stop. |
| 309, 337 | Stage delivery and axe work for the visitor at the entrance. Review pole and tool frames and compare the held triangles to the shell. These comparison poses are excluded from offline trajectory claims. |

For every capture inspect the seven PNGs, including camera framing, cutaway
selection and carried object. A PNG signature verifies file presence only.
Verify that the active bay follows the visitor and the inactive neighbour stays
closed. Check the time, body, roof and furniture on pause/reload. Cross-check
against InteriorCheck for the same offline sleeping and dialogue controls and
its separate replay. The baseline uses a snapshot round trip in memory.

Use `surface_crossings` first. Six timer samples (84, 165, 208, 251, 309, 337)
store game LOD0 corners as little-endian float32 triples in .xyz and uint32
triangle indices in .tri. A strict edge piercing through a submitted triangle
records a point, both faces and the trace. An assembled shell witness can be
hidden during cutaway. Coplanar contact, containment and unsampled phases remain
inconclusive. Contact with bedding can be intended. Use `findings` to investigate
other samples and possible tunnelling. Actor envelopes use synchronized linear
box sweeps. Static triangles are clipped to conservative endpoint unions. Both
can overstate contact, especially on turns, between separated limbs and during
bed assignment. Check exact witnesses before claiming a visible penetration.
The reload, assignment, approach, departure and equipment gates detect missing
evidence. Review passing order and all observed overlaps separately.

No independently authored bench, uninstalled fittings, alternate outfits,
child poses, full turning cycle, dual-carrier turns, in-between triangle
contacts or GPU material displacement are measured. No inference, graphics,
world speed, memory or storage benchmark is claimed. Raw captures are local
diagnostics and receive no runtime role. Keep captured dimensions, actual
findings and gaps together when handing the result to the next layout study.

## Operating a fitted entrance · #223

Run the following inside the same construction lock with a fresh label for
each attempt. The game pays for the fixture on the seed 47 Lodge plot at
(2, −4) and rechecks the site before occupation. The visitor waits on the
approach while the host exits. Both use the same fitting.

    Build-Editor
    ./Tools/Construction/Entrances.ps1
    foreach($tier in 0..3){
        ./Tools/Construction/Dwelling.ps1 -EntranceStudy -Label "EntryFollow$tier" -Fidelity $tier
        ./Tools/Construction/Dwelling.ps1 -EntranceStudy -Label "EntryOver$tier" -Fidelity $tier -Overhead
    }
    ./Tools/Construction/Dwelling.ps1 -EntranceStudy -Label EntryJamb -Reverse
    ./Tools/Construction/Dwelling.ps1 -EntranceStudy -Label EntryCord -Reverse -LegacyEntrance

Follow and overhead retain the resident cutaway. Reverse retains the exterior
wall, starting at `a2906e5`. On `3bff839` all ten sessions used the cutaway.
Those runs yielded 220 PNGs, motion traces and four landing samples per
spacious pivot trial. Inspect the files under Saved/Validation for each label.
Compare open, pause, reload, cross, leave, exit, yield and guest. The sleep
image records the approach to the bed. Use the #217 study for settled poses.

At `3bff839`, sampled palm errors during engagement reached 0.0000 cm at
the pivot and 2.0281 cm at the woven flap, or 2.3677 cm under the legacy
lintel. A negative reading means release. The landing kept the sampled
low boot vertices at least 15.56 cm inside its edges. The waiting visitor’s
head stayed 132.78 to 134.69 cm above the root at frames 330 and 390.
These are sampled checks. Continuous body and tool contacts remain in #224.
