# Make a traceable Windows archive. Run after building the Editor for this tree.
param([ValidateSet('Development','Shipping')][string]$Configuration='Development',
    [string]$Archive='',[switch]$CheckOnly,
    [string]$Engine='')
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/..").Path
function Test-ProjectConfig {
    # UE 5.7 initializes the Android file server token even with its networking
    # turned off. Leaving the module enabled dirties DefaultEngine.ini on cook.
    $project=Get-Content -LiteralPath "$root/Genisis.uproject" -Raw | ConvertFrom-Json
    $disabled=@($project.Plugins|Where-Object {$_.Name -eq 'AndroidFileServer' -and $_.Enabled -eq $false})
    if(Select-String -Quiet -Pattern '^\s*SecurityToken\s*=\s*\S' -LiteralPath "$root/Config/DefaultEngine.ini"){
        throw 'A generated Android file server token is present in project config. Do not stage or package it.'
    }
    if(!$disabled.Count){throw 'Disable the unused AndroidFileServer plugin to prevent a config write during cook.'}
}
Test-ProjectConfig
if($CheckOnly){'PASS Windows project config, Android file server inactive with no generated token';return}
if(!$Engine){$Engine=(& "$PSScriptRoot/Engine.ps1")}
if(!$Archive){$Archive=if($Configuration -eq 'Shipping'){'Shipping'}else{'Package'}}
if(!(Test-Path -LiteralPath "$root/Genisis.uproject") -or $Archive -notmatch '^[A-Za-z0-9_-]+$'){throw 'Check project and archive name'}
$free=[math]::Round((Get-Item $root).PSDrive.Free/1GB,2)
$head=git -C $root rev-parse HEAD
if($LASTEXITCODE){throw 'Use a Git checkout to record the build revision'}
$changes=@(git -C $root status --porcelain --untracked-files=all)
if($LASTEXITCODE -or $changes.Count){throw "Uncommitted files in $root, inspect before packaging"}
$dest="$root/Saved/$Archive"
if(Test-Path $dest){throw "Use a fresh archive directory. $dest exists."}
$started=Get-Date
Write-Output "Packaging $Configuration $head in $dest from $root at $started, free $free GiB"
& "$Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$root/Genisis.uproject" -noP4 -platform=Win64 "-clientconfig=$Configuration" -unattended -utf8output -map=/Game/Maps/Clearing -build -cook -stage -pak -archive "-archivedirectory=$dest" -NoCompileEditor
if($LASTEXITCODE){throw "BuildCookRun failed, code $LASTEXITCODE"}
$name=if($Configuration -eq 'Development'){'Genisis.exe'}else{'Genisis-Win64-Shipping.exe'}
$game="$dest/Windows/Genisis/Binaries/Win64/$name"
if(!(Test-Path "$dest/Windows/Genisis.exe") -or !(Test-Path $game)){throw "No playable game in $dest"}
$files=Get-ChildItem "$dest/Windows/Genisis/Content/Paks" -File
if(!($files | Where-Object LastWriteTime -ge $started)){throw 'Missing freshly cooked files'}
Test-ProjectConfig
if((git -C $root rev-parse HEAD) -ne $head -or (git -C $root status --porcelain)){throw 'Source changed during packaging'}
$manifest=foreach($file in @((Get-Item "$dest/Windows/Genisis.exe"),(Get-Item $game))+$files){
    [ordered]@{path=$file.FullName.Substring($dest.Length+1);size=$file.Length;sha256=(Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash}
}
[ordered]@{started=$started.ToUniversalTime().ToString('o');ended=[datetime]::UtcNow.ToString('o');head=$head;tree=(git -C $root rev-parse 'HEAD^{tree}');configuration=$Configuration;files=$manifest} | ConvertTo-Json -Depth 6 | Set-Content "$dest/Build.json"
Write-Output "Built $head $Configuration $game"
