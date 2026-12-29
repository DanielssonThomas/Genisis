# Review Basket and Load in Unreal

[Import.py](Import.py) runs in a Windows Genisis checkout with Unreal 5.7.4 build 51494982.
Use these commands in place of the original checkout-specific import example in the
[art guide](../../Art/CarryingGear/README.md). The editor must open the Genisis.uproject
beside this checkout's Tools and Content directories. The commandlet checks paths and
file hashes. The runner must verify the checkout revision separately.

## Prepare the review

1. Use the reserved runner, a fresh GenisisEditor build and a private run directory
   outside Content and the trial. Keep the runner's timeout and process controls.
   Record a Content hash inventory before launch.
2. Supply the reviewed Basket.fbx, Load.fbx, export.json and audit.json from the
   original Basket trial under `Saved/CarryingGear/Basket-<label>`. Pass the folder
   name once, without path separators. The label accepts 1–32 ASCII letters,
   digits, underscores or hyphens. Keep files and folders free of links and junctions.
   The commandlet checks all four files against pinned hashes. A new Blender export
   or the Pack pilot cannot substitute for them.
3. Use `GearReopen` for existing packages. The imported source paths must resolve
   to those exact trial files. A clone alone lacks the private trial, and moving or
   renaming it can invalidate the saved source paths. Preserve the originals.
   Use `GearImport` only in an isolated review checkout where
   `Content/Art/CarryingGear` and its registry entries are absent. Never remove
   tracked assets to rerun import in a working checkout.

## Run one mode per process

From the project root in PowerShell 7, set `$run` to the fresh run directory and
`$trial` to the actual folder name, for example `Basket-review01`.

```powershell
$mode = 'GearReopen'
$editor = 'C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$log = Join-Path $run "$mode.log"
if (Test-Path -LiteralPath $log) { throw 'Existing log' }
& $editor "$PWD/Genisis.uproject" -run=pythonscript "-script=$PWD/Tools/CarryingGear/Import.py" `
    '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False' `
    -unattended -NoSound -NoSplash -NoLiveCoding -NullRHI -NoP4 -OfflineLock -NoAnalytics -RenderOffscreen `
    "-UserDir=$run/$mode" "-abslog=$log" "-$mode" "-GearTrial=$trial"
if ($LASTEXITCODE -ne 0 -or !(Select-String -LiteralPath $log -SimpleMatch "Gear117 $mode complete" -Quiet)) {
    throw "Inspect $mode failure before continuing"
}
```

Inspect warnings and compare Content against the inventory. Import may add only
Basket.uasset and Load.uasset. Preserve partial output if either save fails.
After import, reopen in a fresh process with the same trial and compare both logged
package hashes. Reopen must leave all Content unchanged. Check that missing,
duplicate and traversal trial arguments fail before import. Headless checks cover
mesh data, collision and the Paint binding. Fit, lighting, gameplay and save
reload still need separate review.
