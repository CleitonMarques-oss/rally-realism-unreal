$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Engine = if ($env:UE_ENGINE) { $env:UE_ENGINE } else { "C:\Program Files\Epic Games\UE_5.9" }
$Editor = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor.exe"
$Build = Join-Path $Engine "Engine\Build\BatchFiles\Build.bat"
$Project = Join-Path $Root "RallyRealism.uproject"
foreach ($Path in @($Editor, $Build, $Project)) {
    if (-not (Test-Path $Path)) { throw "Nao encontrado: $Path" }
}
& $Editor $Project -run=PythonScript -Script="$Root\Scripts\create_materials.py" -unattended -nopause
if ($LASTEXITCODE -ne 0) { throw "create_materials.py falhou ($LASTEXITCODE)" }
& $Build RallyRealismEditor Win64 Development "-Project=$Project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw "Build do editor falhou ($LASTEXITCODE)" }
Write-Host "Setup concluido: materiais em Content/Rally e editor compilado."
