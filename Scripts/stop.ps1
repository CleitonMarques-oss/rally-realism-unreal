$Root = Split-Path -Parent $PSScriptRoot
$PidFile = Join-Path $Root ".stream-pids.json"
if (Test-Path $PidFile) {
    $Pids = Get-Content $PidFile -Raw | ConvertFrom-Json
    foreach ($Id in @($Pids.Game, $Pids.Signaling)) {
        if ($Id) { Stop-Process -Id $Id -Force -ErrorAction SilentlyContinue }
    }
    Remove-Item $PidFile -Force
}
Get-Process RallyRealism -ErrorAction SilentlyContinue | Stop-Process -Force
Write-Host "Streaming encerrado. Desligue a maquina para nao gerar custo ocioso."
