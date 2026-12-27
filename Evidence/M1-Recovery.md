# Genisis handover · Milestone 1 recovery

Stop here for review. Settlers and the hare use the published Milestone 1 art. Keep Blender 5.3.1 and UE 5.7. No resculpting, weight changes, pose corrections or Milestone 2 work was authorized.

## Recovery points

| Local Git ref | Contents |
| --- | --- |
| `art/m1-cast` · a42bc4d | Published Lakeside assets including the byte-original 4.3 files, generators and FBX importer |
| `checkpoint/art-1.5` · e242af8 and `review/art-1.5-correction` · ee7b05a | Rejected character iterations |
| `checkpoint/before-m1-recovery` · a1314ef | Complete pre-recovery source and assets. Raw worktree archive under `Saved/Lake/Recovery/worktree.tar` |
| `art/m1-cast-blender53` · 8669a23 | Same published tree with only seven direct Blender 5.3.1 saves changed |
| `recovery/m1-cast` | Integrated recovery including later terrain, environment, diagnostics and these notes |

The asset tags contain historical project files. Use the integrated branch for a separate checkout. Keep the existing working branch and index intact. The tagged historical launcher targets older Blender. Use the integrated tools below.

## Restore and regenerate

Run from the root in PowerShell. Without `-Restore` the checker only reads. Save any newer edits before restoring. Each restore replaces just the named family in the working tree. Shared files are checked separately.

```powershell
.\Tools\Lakeside\Baseline.ps1
.\Tools\Lakeside\Baseline.ps1 -Family people -Restore
.\Tools\Lakeside\Baseline.ps1 -Family hare -Restore
.\Tools\Lakeside\Baseline.ps1 -Family shared -Restore
```

All 35 objects passed. The six settler scenes, hare scene, two skeletons, six human clips, three animal clips, meshes, cords and paint live under `Art/Lakeside` and `Content/Art/Lakeside`. All 22 Unreal packages and six scripts match the publication. `settlers.py`, `gestures.py`, `hare.py`, `forms.py`, `export.py` and `Tools/Lakeside/Import.py` preserve the original pipeline. Avoid running the old generator directly in the checkout.

To independently compare the scenes, extract the originals into a fresh directory. Append `convert` to the Inspect command with a **new, absent** destination in place of `Art/Lakeside` to reproduce the native copies without modelling.

```powershell
$b="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe"
$d=New-Item -ItemType Directory -Force "Saved/Lake/Original-$([guid]::NewGuid())"
git archive -o "$d/source.tar" art/m1-cast Art/Lakeside
tar.exe -xf "$d/source.tar" -C $d.FullName
& $b -b --factory-startup --python-exit-code 1 --python Tools/Lakeside/Inspect.py -- "$d/Art/Lakeside" Art/Lakeside
```

After building GenisisEditor, run `.\Tools\Lakeside\Assets.ps1 -Family all` for a disposable regeneration in `Saved/Lake/Trials`. Options include `people`, `hare` and `woodland`. ExportCast reads the saved scenes, exports FBX, then the original importer runs in a separate UE project. Keep the published packages in the game. Woodland uses its own forms, importer and copy of the newer paint graph.

## Runtime and evidence

Grove plays the original gestures and hare clips. The later character morphs, dyes and body scaling are inactive. Settlers share the original outfit colours. Ordinary camps retain the newer population support, woodland, timber, water, lighting, quality options and terrain generation. No simulation, schema 17 or offline rule changes were required.

[Local comparison gallery](../Saved/Lake/Recovery/Review.html) pairs original frames on the left with fresh captures on the right. Reproduce with `.\Tools\Lakeside\Capture.ps1 -Mode Stills -M1Light -Label Recovered`. Repeat for Fit, Winter, Pilot, Swap, Film, Hare and Orbit. Run `python Tools/Lakeside/RecoveryReview.py` with FFmpeg and ffprobe on PATH and the local `Saved/Lake/Final*` evidence present. Those historical captures and the pre-1.5 camera and lighting code in `Saved/Lake/Pre15` are local evidence outside Git.

The clearing used seed 731, tier 3, original pose timing, lights, exposure and camera paths. Logs matched 68 still records and 11 conversation samples. The hare used the same tracking code and 139 frames at 30 fps. It has no per-frame camera log. The silhouettes, poses and movement agree visually. Retained vegetation and terrain change the background and cast shadows. Default-light runs include an eight-person camp at seed 473. Tools/Check, GenisisEditor, offline storage/reload with zero provider calls, selection, live playback and fresh Win64 Development clearing and camp runs passed.

## Defects retained

- Blender 5.3.1 comparisons passed for geometry, rigs, weights, paint, UVs, material graphs, animation keys and sampled poses. Across 3,582 samples in 39 mesh and action combinations, the tested sleeve, forearm, torso, hip, front paw, head and ear contacts held. Walk, Idle, Listen and Bound closed cleanly. No obvious playback instability appeared in the captures. Untested joints and transitions remain unverified.
- Three of 15 surface tests failed. In Hesitate the forearms enter the tunic on Finn frames 49–94, Birch 50–94 and FinnWinter 47–96. Winter forearms also cross each other. No between-speaker arm collisions appeared in 121 sampled poses with timing offsets.
- Local edges at least 1 cm long stretched up to 4.43× at Mara’s shoulder in Reach frame 82, 3.20× in Indicate frame 42, 2.45× on Finn in Hesitate frame 68 and 1.89× at the hare’s torso in Bound frame 12. These measurements describe individual edges.
- Isolated FBX reimport reported mismatched relative bind matrices on all ten skins including cords. The SDK rebuilt and validated ten bind poses in that trial. No regenerated package replaced a historical one.

The read-only Blender checks are `Tools/Lakeside/Deformation.py`, `Tools/Lakeside/Exchange.py` and `Art/Lakeside/clearance.py -- Finn/Hesitate Birch/Hesitate FinnWinter/Hesitate`. The latter returns failure by design when crossings are present. See `Saved/Lake/Recovery` for VerifiedNative.txt, Contacts53.txt, Pair.txt, Deformation.txt, Bind.log, Storage.log and Camera.json.
