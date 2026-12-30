# Basket and pack pilots · #117

At village distance, look for a short flared straw basket or a taller blue pack. An empty carrier has a dark opening. A cloth bundle rises above it under load. The cinch can be subtle in the reduced view. Check exact goods, volume and overload in the Pack inspector. These review sources leave gameplay, saves, replay and Unreal registration unchanged.

## Source and placement

[basket.py](basket.py) owns the flared straw shell and the shared gathered Load. [pack.py](pack.py) builds a 34 cm deep bag from mouth to heel, with rounded corners, a folded leather flap and two dark ties. Both reuse the [Lakeside mesh helpers](../Lakeside/forms.py) and their single Paint slot. There are no external textures, random seeds, downloaded models, skeletons or clips in the props. The accepted [cast](../Lakeside/README.md) supplies read-only fit references.

All static objects use centimetres, +X forward, +Z up and a common mouth anchor as origin. In the rest pose place either shell at the Chest head plus (-30 − d, 0, 24) cm in body axes. The fit table in [Pilot.py](../../Tools/CarryingGear/Pilot.py) gives the garment depth adjustment d. Apply Chest motion relative to rest, then the character world transform once. The original pilot bindings intentionally enter the garment. They are excluded from the runtime variants. Keep the rigid wall and bundle clear of the body.

[Preview.py](../../Tools/CarryingGear/Preview.py) owns the four illustrative states. Hide Load when empty. Translate it along the shell’s local Z by −7 cm for occupied, −3 cm for full or +1 cm for any excess. Even extreme excess exposes only 11 cm above the rim. Use the existing occupied-volume and overload rules for future runtime selection. Never pass item identity, custody, mass or individual batches to these meshes.

## Fitted runtime shells

The [strap generator](straps.py) replaces the two short bindings on copies of the pilot shells. It lofts leather from the upper rim over the shoulders, around each armhole and back to the lower shell. Each profile is one static mesh per carrier with the original Paint slot. Grove attaches the mesh and the original Load to the same chest transform. Mara, MaraWinter, Finn and FinnWinter have separate fits. Linn and Birch share Medium, with a 2 cm depth adjustment. The Classic and unclothed procedural figures use scaled assemblies because their chest sections differ. Neither the simulation nor saves store a fit.

Use a clean checkout, the same private Blender setup below and a fresh trial directory directly under Saved/CarryingGear. The first step saves editable scenes, exports FBX, reimports and checks topology, paint, normals, UVs and measurements. The second requires both seams, verifies shoulder, front and underarm routing, checks proximity on the shoulder and breast, and rejects intersections with the six posed bodies at every integral frame of Walk and Reach. It does not evaluate every animation blend, necklace, growth morph or generated body.

```powershell
$trial = (New-Item -ItemType Directory -Path 'Saved/CarryingGear/Fit01').FullName
foreach ($stage in 'BuildShells','Fit') {
    & $blender -b --factory-startup --disable-autoexec -noaudio --python-exit-code 1 --python "$PWD/Tools/CarryingGear/$stage.py" -- $trial
    if ($LASTEXITCODE) { throw "$stage failed" }
}
```

For a negative control, pass an original Basket.blend pilot file to Fit.py instead of a trial directory. Expect missing shoulder and underarm geometry and intersections. Follow the [fitted import guide](../../Tools/CarryingGear/README.md#fitted-shells) and inspect [in-game views](../../docs/validation.md#carrying-gear-in-the-editor) before accepting changes.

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

## Unreal review

Follow the [guarded import and reopen guide](../../Tools/CarryingGear/README.md).
Keep the approved Basket and Load packages intact. The Pack trial supplies only
the Pack shell to Unreal. Its separate Load export remains a Blender comparison.

Compare lit village and close views with the four boards, then check chest binding
through Walk and Reach before integrating. The inspector remains authoritative
for volume and overload.
