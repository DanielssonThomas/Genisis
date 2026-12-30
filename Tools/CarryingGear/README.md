# Review Basket, Load and Pack in Unreal

[Import.py](Import.py) runs in a Windows Genisis checkout with Unreal 5.7.4 build
51494982. It checks project paths, source hashes and Content. The reserved runner
must verify the checkout revision, use a fresh GenisisEditor build and retain
timeout and process controls. Record a Content hash inventory before launch.

## Select the reviewed files

Keep each original [Blender trial](../../Art/CarryingGear/README.md) under
`Saved/CarryingGear/<gear>-<label>`. Pass only the folder name. The label accepts
1–32 ASCII letters, digits, underscores or hyphens. Avoid links and junctions.
The saved import paths must resolve to these files on reopen. A clone alone lacks
the private trials. A regenerated export cannot substitute for the reviewed bytes.

- Basket needs Basket.fbx, Load.fbx, export.json and audit.json.
- Pack needs Pack.fbx, create.json, export.json, audit.json and preview.json.
  Its Load.fbx is ignored. Every Pack operation requires the original approved
  Basket.uasset and Load.uasset hashes pinned in `APPROVED`. A new Basket import
  does not establish that approval.

## Run one mode per process

Use the row matching the existing files in `Content/Art/CarryingGear`. Do not
remove tracked assets to repeat an import. Each import refuses existing targets.

| Initial files | Mode | Trial | Result |
| --- | --- | --- | --- |
| Directory and registry entries absent in an isolated checkout | GearImport | Basket | Create Basket and Load |
| Basket and Load | GearReopen | Basket | Inspect the pair |
| Approved Basket and Load | GearPackImport | Pack | Create Pack only |
| All three | GearPackReopen | Pack | Inspect Pack and verify the pair by hash |
| All three | GearReopen | Basket plus `-GearPackTrial=Pack-<label>` | Inspect all three |

From the project root in PowerShell 7, set `$run` to a fresh private directory
outside Content and the trials. Select the mode and actual folder names below.
Use the extra selector only for the last row. Basket reopen rejects an unexpected
Pack unless both trials are supplied.

```powershell
$mode = 'GearPackReopen'
$trial = 'Pack-review01'
$extra = @()
# For the last row use GearReopen, the Basket trial and $extra = @('-GearPackTrial=Pack-review01')
$editor = 'C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$log = Join-Path $run "$mode.log"
if (Test-Path -LiteralPath $log) { throw 'Existing log' }
& $editor "$PWD/Genisis.uproject" -run=pythonscript "-script=$PWD/Tools/CarryingGear/Import.py" `
    '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False' `
    -unattended -NoSound -NoSplash -NoLiveCoding -NullRHI -NoP4 -OfflineLock -NoAnalytics -RenderOffscreen `
    "-UserDir=$run/$mode" "-abslog=$log" "-$mode" "-GearTrial=$trial" @extra
if ($LASTEXITCODE -ne 0 -or !(Select-String -LiteralPath $log -SimpleMatch "Gear117 $mode complete" -Quiet)) {
    throw "Inspect $mode failure before continuing"
}
```

Inspect warnings and compare Content against the inventory. Only the new packages
in the selected row may appear. Preserve partial output after failure. After a
successful import, reopen in a fresh process with the same trial and compare
every logged package hash. After Pack, also run the last row. Reopen must leave
all Content unchanged.

In isolated reviews check that missing, duplicate, traversal and wrong-shell
arguments fail before import. Confirm refusal of an existing target, unexpected
files and mismatched prerequisite hashes without changing tracked packages.
The commandlet checks imported source paths, normals settings, vertex colour,
UVs, geometry, collision and the Paint binding. Lit fit, gameplay and save reload
need separate review.

## Fitted shells

[BuildShells.py](BuildShells.py) and [Fit.py](Fit.py) produce the [runtime variants](../../Art/CarryingGear/README.md#fitted-runtime-shells) in a private trial. Keep the approved pilots, their imports and their hashes unchanged. These variants have their own destination in Content/Art/CarrierShells. Only run creation in a disposable checkout where that destination does not yet exist. Use the same clean, pinned commandlet setup and Content inventory as above. For the fitted trial Fit01, run each mode in a fresh process.

```powershell
foreach ($mode in 'CreateShells','ReopenShells') {
    $log = Join-Path $run "$mode.log"
    if (Test-Path -LiteralPath $log) { throw 'Existing log' }
    & $editor "$PWD/Genisis.uproject" -run=pythonscript "-script=$PWD/Tools/CarryingGear/ImportShells.py" `
        '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False' `
        -unattended -NoSound -NoSplash -NoLiveCoding -NullRHI -NoP4 -OfflineLock -NoAnalytics -RenderOffscreen `
        "-UserDir=$run/$mode" "-abslog=$log" "-$mode" "-FittedTrial=Fit01"
    if ($LASTEXITCODE -or !(Select-String -LiteralPath $log -SimpleMatch 'CarrierShells complete' -Quiet)) {
        throw "$mode failed"
    }
}
```

Check for ten new packages only. Compare the logged SHA-256 values across processes. Reopen requires the exact original FBX paths and matching trial export hashes.
