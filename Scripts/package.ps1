$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Engine = if ($env:UE_ENGINE) { $env:UE_ENGINE } else { "C:\Program Files\Epic Games\UE_5.9" }
$UAT = Join-Path $Engine "Engine\Build\BatchFiles\RunUAT.bat"
$Project = Join-Path $Root "RallyRealism.uproject"
$Out = Join-Path $Root "Build\Windows"
& "$PSScriptRoot\setup.ps1"
& $UAT BuildCookRun "-project=$Project" -noP4 -platform=Win64 -clientconfig=Shipping -cook -allmaps -build -stage -pak -archive "-archivedirectory=$Out" -utf8output
if ($LASTEXITCODE -ne 0) { throw "BuildCookRun falhou ($LASTEXITCODE)" }
$Exe = Get-ChildItem -Path $Out -Filter "RallyRealism.exe" -Recurse | Select-Object -First 1
if (-not $Exe) { throw "RallyRealism.exe nao encontrado em $Out" }
Write-Host "Empacotado: $($Exe.FullName)"
