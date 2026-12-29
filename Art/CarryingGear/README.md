# Back basket pilot · #117

The player following a settler should see a hollow basket at rest and a cloth bundle rising above its rim when loaded. The cinch should read at village distance. Exact goods stay in Pack. These are review sources for the basket only. No gameplay, saving, replay or Unreal asset registration changes here.

## Source and placement

[basket.py](basket.py) owns the original deterministic ring profiles, staggered straw colours, leather loops and gathered lining. It reuses the approved [Lakeside mesh helpers](../Lakeside/forms.py) and their single Paint slot. There are no external textures, random seeds, downloaded models, skeletons or clips in the prop. The accepted [cast](../Lakeside/README.md) supplies read-only fit references.

Both static objects use centimetres, +X forward, +Z up and the centre of the mouth as origin. In the rest pose place Basket at the Chest head plus (-30 − d, 0, 24) cm in body axes. The fit table in [Pilot.py](../../Tools/CarryingGear/Pilot.py) gives the garment depth adjustment d. Apply Chest motion relative to rest, then the character world transform once. Bindings intentionally enter the garment. Keep the rigid wall and bundle clear of the body.

[Preview.py](../../Tools/CarryingGear/Preview.py) owns the four illustrative states. Hide Load when empty. Translate it along the basket’s local Z by −7 cm for occupied, −3 cm for full or +1 cm for any excess. Even extreme excess exposes only 11 cm above the rim. Use the existing occupied-volume and overload rules for future runtime selection. Never pass item identity, custody, mass or individual batches to these meshes.

## Reproduce in Blender 5.3.1

Use the reserved machine, a clean pinned checkout and a fresh isolated Blender profile. Run from the project root in a disposable PowerShell 7 process under the shared lock. Keep logs and profile outside the trial. This example assumes the runner has already set process-local BLENDER_USER_CONFIG, BLENDER_USER_SCRIPTS, BLENDER_USER_DATAFILES, BLENDER_USER_EXTENSIONS, TEMP and TMP to new private directories.

```powershell
$blender = "$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe"
$entry = (Resolve-Path 'Tools/CarryingGear/Pilot.py').Path
$label = 'pilot01'
foreach ($stage in 'create','export','audit','preview') {
    & $blender -b --factory-startup --disable-autoexec -noaudio --python-exit-code 1 --python $entry -- $stage $label
    if ($LASTEXITCODE -ne 0) { throw "Basket $stage failed" }
    if (-not (Test-Path -LiteralPath "Saved/CarryingGear/Basket-$label/$stage.json" -PathType Leaf)) {
        throw "Missing $stage receipt"
    }
}
```

All files stay in a fresh `Saved/CarryingGear/Basket-<label>`. Each stage records Blender version and SHA-256 input and output hashes. Only letters, digits, hyphens and underscores are accepted in a label, up to 32 characters. A changed input, unexpected file, linked trial path or existing destination stops the run. Preserve failed trials. Use a new label for another attempt. Make hand edits in a separate working copy. Keep the original trial and revision for rollback.

1. **create** writes an editable Basket.blend with Basket and Load.
2. **export** reopens it and writes Basket.fbx and Load.fbx separately with the Lakeside −Y/Z axis preset, FBX scale units, sRGB vertex colours and no animation.
3. **audit** reopens the source independently, checks scale, pivot, closed geometry, winding, normals, UVs and paint, then compares each clean Blender FBX import to the source. See [Audit.py](../../Tools/CarryingGear/Audit.py) and audit.json for measured fields and tolerances.
4. **preview** samples Walk 1, 8 and 16 and Reach 24 and 82. It checks both binding contacts, body crossings and insert clearance, then writes Mara.png, Finn.png, MaraWinter.png and FinnWinter.png at Walk 8. Read columns left to right as empty, occupied, full and excess. Rows show front, profile, rear, tilted and reduced tilted views. Inspect the lip, cinch, belt, cords, hair and arm clearance in each board. Compare against the same cast and pose when tuning.

The boards use Workbench studio light and vertex colour. Surface pair counts cannot establish visual quality, acceptable strap depth or clearance throughout a clip. Review the boards before any extension. Unreal import, actual matte slot, collision, picking, motion transitions, performance, packaged play, offline saves and replay remain separate gates.
