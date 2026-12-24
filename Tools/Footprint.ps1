[CmdletBinding(SupportsShouldProcess)]
param([switch]$CleanRoutes)
$ErrorActionPreference = 'Stop'
$root = (Get-Item (Split-Path $PSScriptRoot)).FullName
if (!(Test-Path -LiteralPath "$root/Genisis.uproject")) { throw "Run from a Genisis checkout" }
function Measure-Tree([string]$Label, [string[]]$Paths) {
    $total = 0L
    foreach ($path in $Paths) {
        if (Test-Path -LiteralPath $path) {
            $total += [long](Get-ChildItem -LiteralPath $path -File -Recurse -Force |
                Measure-Object Length -Sum).Sum
        }
    }
    Write-Output ("{0,14:N0} bytes  {1}" -f $total,$Label)
}
$game="$root/Saved/Package/Windows/Genisis"
$routes="$root/Saved/Routes"
$source = @('Source','Config','Tools','Content','Genisis.uproject','README.md','.gitignore') |
    ForEach-Object {Join-Path $root $_}
Measure-Tree 'Project inputs including assets' $source
Measure-Tree 'Cooked package payload' @("$game/Content","$game/Config","$game/Binaries","$root/Saved/Package/Windows/Engine","$root/Saved/Package/Windows/Genisis.exe")
Measure-Tree 'Packaging scratch' @("$root/Saved/Cooked","$root/Saved/StagedBuilds")
Measure-Tree 'Build intermediates' @("$root/Intermediate")
Measure-Tree 'Editor and game binaries' @("$root/Binaries")
Measure-Tree 'Project derived data' @("$root/DerivedDataCache")
Measure-Tree 'Shared DDC and Zen (read only)' @("$env:LOCALAPPDATA/UnrealEngine/Common/DerivedDataCache","$env:LOCALAPPDATA/UnrealEngine/Common/Zen")
Measure-Tree 'Installed Ollama blobs (read only)' @($(if ($env:OLLAMA_MODELS) {"$env:OLLAMA_MODELS/blobs"} else {"$HOME/.ollama/models/blobs"}))
Measure-Tree 'Game saves' @("$game/Saved/Worlds")
Measure-Tree 'Ten day test slot' @("$game/Saved/Worlds/StorageTest")
Measure-Tree 'Explicit game replays' @("$game/Saved/Replays")
Measure-Tree 'Editor saves' @("$root/Saved/Worlds")
$generated=Get-ChildItem -LiteralPath "$root/Saved" -Recurse -File
foreach ($category in @('log|err','utrace|ucache','csv|vram')) {
    $bytes=($generated | Where-Object { $_.Extension -match "^\.($category)$" } | Measure-Object Length -Sum).Sum
    Write-Output ("{0,14:N0} bytes  Saved file types {1}" -f $bytes,$category)
}
# No wildcards for deletion. Only the named benchmark's derived data is eligible.
if (!(Test-Path -LiteralPath $routes)) {return}
foreach ($entry in @("$root/Saved",$routes)) {
    if ((Get-Item -LiteralPath $entry).Attributes -band [IO.FileAttributes]::ReparsePoint) {throw 'Linked directories excluded'}
}
$eligible=Get-ChildItem -LiteralPath $routes -File | Where-Object {
    $_.Name -match '^(before|after|test|strict|stress|(rules|local)-[15]-[123])(-timers|-insights)?(\.(csv|log|vram|utrace|ucache)|-backup-[0-9.\-]+\.log)$' -and
    !($_.Attributes -band [IO.FileAttributes]::ReparsePoint)
}
if ($CleanRoutes -and (Get-Process Genisis,UnrealInsights -ErrorAction SilentlyContinue)) {throw 'Close the game and Insights before cleanup'}
foreach ($file in $eligible) {
    if ($CleanRoutes) {
        if ($PSCmdlet.ShouldProcess($file.FullName, 'Remove generated benchmark output')) {
            Remove-Item -LiteralPath $file.FullName
        }
    } else {
        Write-Output ("Dry run   {0,12:N0}  {1}" -f $file.Length,$file.FullName)
    }
}
