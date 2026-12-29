# Basket and pack pilots · #117

At village distance, look for a short flared straw basket or a taller blue pack. An empty carrier has a dark opening. A cloth bundle rises above it under load. The cinch can be subtle in the reduced view. Check exact goods, volume and overload in the Pack inspector. These review sources leave gameplay, saves, replay and Unreal registration unchanged.

## Source and placement

[basket.py](basket.py) owns the flared straw shell and the shared gathered Load. [pack.py](pack.py) builds a 34 cm deep bag from mouth to heel, with rounded corners, a folded leather flap and two dark ties. Both reuse the [Lakeside mesh helpers](../Lakeside/forms.py) and their single Paint slot. There are no external textures, random seeds, downloaded models, skeletons or clips in the props. The accepted [cast](../Lakeside/README.md) supplies read-only fit references.

All static objects use centimetres, +X forward, +Z up and a common mouth anchor as origin. In the rest pose place either shell at the Chest head plus (-30 − d, 0, 24) cm in body axes. The fit table in [Pilot.py](../../Tools/CarryingGear/Pilot.py) gives the garment depth adjustment d. Apply Chest motion relative to rest, then the character world transform once. Bindings intentionally enter the garment. Keep the rigid wall and bundle clear of the body.

[Preview.py](../../Tools/CarryingGear/Preview.py) owns the four illustrative states. Hide Load when empty. Translate it along the shell’s local Z by −7 cm for occupied, −3 cm for full or +1 cm for any excess. Even extreme excess exposes only 11 cm above the rim. Use the existing occupied-volume and overload rules for future runtime selection. Never pass item identity, custody, mass or individual batches to these meshes.

## Reproduce in Blender 5.3.1

Use the reserved machine, a clean pinned checkout and a fresh isolated Blender profile. Run from the project root in a disposable PowerShell 7 process under the shared lock. Keep logs and profile outside the trial. This example assumes the runner has already set process-local BLENDER_USER_CONFIG, BLENDER_USER_SCRIPTS, BLENDER_USER_DATAFILES, BLENDER_USER_EXTENSIONS, TEMP and TMP to new private directories.

```powershell
$blender = "$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe"
$entry = (Resolve-Path 'Tools/CarryingGear/Pilot.py').Path
$gear = 'Pack'
$label = 'pilot01'
foreach ($stage in 'create','export','audit','preview') {
    & $blender -b --factory-startup --disable-autoexec -noaudio --python-exit-code 1 --python $entry -- $stage $label $gear
    if ($LASTEXITCODE -ne 0) { throw "$gear $stage failed" }
    if (-not (Test-Path -LiteralPath "Saved/CarryingGear/$gear-$label/$stage.json" -PathType Leaf)) {
        throw "Missing $stage receipt"
    }
}
```

Choose `Pack` or `Basket` for the whole run. Omitting the last argument still selects Basket. Files stay in a fresh `Saved/CarryingGear/<gear>-<label>`. Each stage records shell, Blender version and SHA-256 input and output hashes. Only letters, digits, hyphens and underscores are accepted in a label, up to 32 characters. A changed input, unexpected file, linked trial path or existing destination stops the run. Preserve failed trials. Use a new label for another attempt. Make hand edits in a separate working copy. Keep the original trial and revision for rollback.

1. **create** writes an editable Pack.blend or Basket.blend with the chosen shell and Load.
2. **export** reopens it and writes the shell FBX and Load.fbx separately with the Lakeside −Y/Z axis preset, FBX scale units, sRGB vertex colours and no animation. Each trial has its own Load export for comparison. Preserve the existing basket and Load exports.
3. **audit** reopens the source independently, checks scale, pivot, closed geometry, winding, normals, UVs and paint, then compares each clean Blender FBX import to the source. For Pack, require five positive surface contact counts against the bag in construction order (flap, two ties, two bindings). See [Audit.py](../../Tools/CarryingGear/Audit.py) and audit.json for measured fields and tolerances.
4. **preview** samples Walk 1, 8 and 16 and Reach 24 and 82. It checks both binding contacts, body crossings and insert clearance, then writes Mara.png, Finn.png, MaraWinter.png and FinnWinter.png at Walk 8. Read columns left to right as empty, occupied, full and excess. Rows show front, profile, rear, tilted and reduced tilted views. Inspect the lip, cinch, belt, cords, hair and arm clearance in each board. Compare against the same cast and pose when tuning.

The boards use Workbench studio light and vertex colour. Surface pair counts cannot establish visual quality, acceptable strap depth or clearance throughout a clip. Review the boards before any extension. Unreal import, actual matte slot, collision, picking, motion transitions, performance, packaged play, offline saves and replay remain separate gates.

## Basket import review only

[Import.py](../../Tools/CarryingGear/Import.py) is a single-use commandlet for the original Basket and Load exports from the reviewed Blender trial at `f79d859`. A new export, including Load from a Pack trial, cannot replace those bytes. The pilot requires the original `Genisis-CarryingGear` sibling checkout on `roadmap/carrying-gear`, a clean approved revision, its fresh GenisisEditor build and the machine reservation. Keep a pre-launch Content hash inventory. Check the original trial and project paths for redirects and require `Content/Art/CarryingGear` to be absent before launch.

Run only after review, from that worktree root in PowerShell 7. Use a fresh private local directory for `$run` outside Content and the original trial. Invoke once per mode under the reserved runner's timeout and process ownership controls.

```powershell
$mode = 'GearImport'
$editor = 'C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$log = Join-Path $run "$mode.log"
if (Test-Path -LiteralPath $log) { throw 'Existing log' }
& $editor "$PWD/Genisis.uproject" -run=pythonscript "-script=$PWD/Tools/CarryingGear/Import.py" `
    '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False' `
    -unattended -NoSound -NoSplash -NoLiveCoding -NullRHI -NoP4 -OfflineLock `
    "-UserDir=$run/$mode" "-abslog=$log" "-$mode"
if ($LASTEXITCODE -ne 0 -or !(Select-String -LiteralPath $log -SimpleMatch "Gear117 $mode complete" -Quiet)) {
    throw "Inspect $mode failure before continuing"
}
```

Check warnings, source hashes and both package hashes in the log. Compare Content with the pre-launch inventory. Only `Basket.uasset` and `Load.uasset` in the new directory may appear. After a successful import, repeat in a fresh process with `$mode = 'GearReopen'` and require both package hashes and all Content to remain unchanged. Preserve any failure, including a partial pair if the second save fails. Never rerun import over existing files.

The commandlet checks the exact FBX and Blender receipts, imported source paths, normal import setting, single Paint slot bound to the existing Lakeside material, non-white vertex colour, UV channel, triangle counts, bounds in centimetres and absence of simple, convex and section collision. It cannot prove the rendered palette or fit. Compare the lit village and close views with the four boards, then check chest binding through Walk and Reach before integrating. The inspector remains authoritative for volume and overload.
