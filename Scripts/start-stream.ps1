param([int]$Quality = 1, [string]$PeerOptions = "", [double]$SafeMargin = 0.04)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Engine = if ($env:UE_ENGINE) { $env:UE_ENGINE } else { "C:\Program Files\Epic Games\UE_5.9" }
$Exe = Get-ChildItem -Path (Join-Path $Root "Build\Windows") -Filter "RallyRealism.exe" -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $Exe) { throw "Build nao encontrado. Rode Scripts\\package.ps1" }
$Signaling = Join-Path $Engine "Engine\Source\Programs\PixelStreaming\WebServers\SignalingWebServer\platform_scripts\cmd\Start_SignalingServer.ps1"
$Player = Join-Path $Root "Web\play.html"
foreach ($Path in @($Signaling, $Player)) {
    if (-not (Test-Path $Path)) { throw "Nao encontrado: $Path" }
}
$Server = Start-Process powershell -ArgumentList @("-NoExit", "-ExecutionPolicy", "Bypass", "-File", $Signaling, "-HttpPort", "80", "-StreamerPort", "8888", "-ServeFile", $Player) -PassThru
$Safe = $SafeMargin.ToString([Globalization.CultureInfo]::InvariantCulture)
$Args = @("-PixelStreamingURL=ws://127.0.0.1:8888", "-RenderOffscreen", "-ForceRes", "-ResX=1920", "-ResY=1080", "-Windowed", "-RallyQuality=$Quality", "-SafeMargin=$Safe")
if ($PeerOptions) { $Args += "-PixelStreamingPeerOptions=$PeerOptions" }
$Game = Start-Process $Exe.FullName -ArgumentList $Args -PassThru
@{ Signaling = $Server.Id; Game = $Game.Id } | ConvertTo-Json | Set-Content (Join-Path $Root ".stream-pids.json")
$Tailscale = Get-Command tailscale -ErrorAction SilentlyContinue
$HostName = $env:COMPUTERNAME
if ($Tailscale) {
    $Status = (& tailscale status --json | ConvertFrom-Json)
    if ($Status.Self.DNSName) { $HostName = $Status.Self.DNSName.TrimEnd('.') }
}
Write-Host "Abra no celular: http://$HostName/play.html"
Write-Host "Sem Tailscale, use o IP local desta maquina na mesma rede Wi-Fi."
Write-Host "Para encerrar: Scripts\\stop.ps1"
