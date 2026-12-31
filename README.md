# Rally Realism (UE 5.9)

## Requisitos
UE 5.9, Visual Studio 2022 (Desenvolvimento de jogos com C++), Git, Python 3 não é necessário (usa o do motor).

## Compilar e rodar
1. `powershell -ExecutionPolicy Bypass -File Scripts\setup.ps1`
2. Abra `RallyRealism.uproject` e clique em Play.

## Controles
Toque: volante deslizante à esquerda; ACELERA, FREIO/RÉ e MAO à direita; CAMERA, RESET, PAUSA, FPS, QUAL no topo.
Teclado: WASD/setas, Espaço, C, R, P, F, Q, Enter. Gamepad: analógico, gatilhos, A (freio de mão).

## Streaming
1. `Scripts\package.ps1`
2. `Scripts\start-stream.ps1`
3. No celular: `http://IP_DO_PC/play.html` e toque em JOGAR.
4. Encerrar: `Scripts\stop.ps1`
Fora de casa: instale o Tailscale no PC e no celular, na mesma conta, e use o IP 100.x.y.z do PC.

## Margem para notch
Acrescente `-SafeMargin=0.07` aos argumentos do jogo em start-stream.ps1.

## Tempos
Cada volta é gravada em Saved\Telemetria\voltas.csv (dentro da pasta do pacote).
