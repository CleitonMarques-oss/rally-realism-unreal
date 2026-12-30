# Rally Realism — Unreal Engine 5.8/5.9

Projeto C++ completo (sem binários proprietários): circuito procedural fechado (~2 km), mata instanciada (900 árvores/220 pedras), poças reflexivas, neblina volumétrica + sol baixo (god rays), carro arcade com drift controlado e suspensão visual, HUD touch vertical (setas/freio/acelera), velocidade/drift na tela.

## Abrir/buildar
1. Instale UE 5.8 (Epic Launcher) num PC com GPU, ou use build na nuvem (abaixo).
2. Abra `RallyRealism.uproject`, aceite compilar o módulo.
3. Play: mundo e carro nascem por código (`ARallyWorld` + `ARallyVehiclePawn`), sem mapa .umap obrigatório.
4. WASD dirige; touch: zonas do HUD (ligar EnhancedInput Touch no editor p/ celular).

## Assets fotorrealistas (próximo passo no editor)
Importe via Interchange os GLB CC0 já baixados em `../rally-game/` (`car.glb`, `pine.glb`, `fir.glb`, `rock.glb`) e texturas PBR ambientCG (`../rally-game/textures/`), substituindo os placeholders instanciados em `RallyWorld::Scatter` e o corpo do pawn. Chuva: crie Niagara `NS_Rain` (streaks finos + splash) e anexe à câmera.

## Build na nuvem sem PC GPU
- **SimplyStream/Strata** (UE 5.8, WebGPU no navegador, plano Free 10 créditos): cadastro travou em 30/12/2026 — Billing Country só UK/Canada/US, Brasil fora da lista; não usar país falso/VPN. Quando liberar: `strata login --email <email>`, `strata init`, `strata ship` nesta pasta → link jogável.
- **Pixel Streaming** (Vagon/Eagle): exige build Windows empacotado + minutos pagos de GPU; só com aprovação de gasto.
- Android: exportar do editor (gráficos reduzidos vs PC).

## Limites honestos
Placeholders de árvore/pedra são primitivas instanciadas até importar os GLB; física é arcade própria (não Chaos Vehicle completo); chuva Niagara e áudio ainda não incluídos.
