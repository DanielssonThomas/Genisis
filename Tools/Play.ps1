param([switch]$CheckOnly, [switch]$FromSource, [string]$GameArgs = '')
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$project = Join-Path $root 'Genisis.uproject'
$package = Join-Path $root 'Saved\Package\Windows'

function Get-LocalModelStatus {
    try {
        Add-Type -AssemblyName System.Net.Http
        $handler = [System.Net.Http.HttpClientHandler]::new()
        $handler.UseProxy = $false
        $handler.AllowAutoRedirect = $false
        $client = [System.Net.Http.HttpClient]::new($handler)
        $client.Timeout = [TimeSpan]::FromSeconds(1)
        $client.BaseAddress = [Uri]'http://127.0.0.1:11434/'
        $status = $client.GetStringAsync('api/status').GetAwaiter().GetResult() | ConvertFrom-Json
        if ($status.cloud.disabled -isnot [bool] -or !$status.cloud.disabled) {
            return 'Cannot verify cloud-disabled Ollama. Offline play is available.'
        }
        $tags = $client.GetStringAsync('api/tags').GetAwaiter().GetResult() | ConvertFrom-Json
        $models = @($tags.models | Where-Object {
            $_.name -is [string] -and $_.name.Trim() -and $_.name.Length -le 96 -and
            $_.name -notmatch 'cloud|[\x00-\x1f\x7f]' -and
            $_.details.format -eq 'gguf' -and $_.details.quantization_level -is [string] -and
            $_.details.quantization_level -and !$_.PSObject.Properties['remote_host']
        })
        if (!$models.Count) { return 'No eligible local models found. Offline play is available.' }
        return "Ollama lists $($models.Count) local model(s). Press F8, L, M in setup to connect."
    } catch {
        return 'Local Ollama unavailable. Offline play is available.'
    } finally {
        if ($client) { $client.Dispose() }
    }
}

Write-Host (Get-LocalModelStatus)
Write-Host 'Press D for First Storm or 2 then Enter for a new eight-person village.'
$exe = Join-Path $package 'Genisis.exe'
if (!$FromSource -and (Test-Path -LiteralPath $exe -PathType Leaf)) {
    if (!(Test-Path -LiteralPath "$package\Genisis\Binaries\Win64\Genisis.exe")) {
        throw 'Incomplete Windows package. Restore its folders or use Play.cmd -FromSource.'
    }
    Write-Host "Packaged game available at $exe"
    if ($CheckOnly) { return }
    $working = $package
} else {
    $version = (Get-Content -Raw -LiteralPath $project | ConvertFrom-Json).EngineAssociation
    $builds = Get-ItemProperty 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue
    $installed = Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version" -ErrorAction SilentlyContinue
    $engine = @($builds.$version, $installed.InstalledDirectory, "$env:ProgramFiles\Epic Games\UE_$version") |
        Where-Object { $_ -and (Test-Path -LiteralPath "$_\Engine\Binaries\Win64\UnrealEditor.exe") } |
        Select-Object -First 1
    if (!$engine) { throw "Source play requires Unreal Engine $version and Visual Studio 2022 C++ tools. See README.md." }
    Write-Host "Source build using $engine (requires Visual Studio 2022 C++ tools)"
    if ($CheckOnly) { return }
    & "$engine\Engine\Build\BatchFiles\Build.bat" GenisisEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
    if ($LASTEXITCODE) { throw 'Genisis build failed. See the build output above.' }
    $exe = "$engine\Engine\Binaries\Win64\UnrealEditor.exe"
    $GameArgs = "`"$project`" -game -NoLiveCoding $GameArgs"
    $working = $root
}

$launch = @{ FilePath = $exe; WorkingDirectory = $working }
if ($GameArgs) { $launch.ArgumentList = $GameArgs }
Start-Process @launch
