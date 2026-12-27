# DF2 Unlock - Etapa 2 (experimental)
Base: Etapa 1 V2, dplayx.dll x86 já validada no DF2 EVO.
Alvo Df2.exe SHA256 A18760D23C229187FB45334E19333BDF738E5030761086BC0EAEC1E3F5669A8C.
Raw Input: Netsock.dll SHA256 059DC3798B1DFCE2429579E00DE218D7E1D51375148990B3EC3EBDEED0CA67B4.

## Instalação
Feche o jogo. Faça backup da dplayx.dll da Etapa 1 e do INI.
Copie dplayx.dll e df2_fps_unlock.ini desta versão para E:\Novalogic\Delta Force 2 EVO.
Não modifique a Netsock.dll. Reinicie em uma missão single-player.
IndependentCameraRotation=0 desabilita apenas a câmera (reinicie).
UnlockFPS=0 desabilita apenas a alteração do agendamento (reinicie).

## Funcionamento
A simulação permanece nativa em 62,5 Hz. O patch de FPS da Etapa 1
é preservado. O wrapper de render normal (call em 0x465E85) processa
somente WM_INPUT pendente usando o próprio WndProc da Netsock,
lê a fila de deltas reais (sem limpar/reconsumir a entrada) e usa
um ângulo temporário durante o render. Restaura os ângulos do ator ao
final. O tick original aplica os mesmos deltas uma única vez.
Suporta escala nativa normal e fórmula de zoom, limites nativos de
pitch e inversão. Não interpola, não aumenta ticks e não registra
outro Raw Input. Não altera arquivo EXE em disco.
Por segurança fica nativo em menu/chat/replay, janela sem foco,
espectador, veículos/montagem, vistas especiais ou Netsock não
verificada. Esta primeira versão é focada em câmera local a pé.

## Diagnóstico
Log: df2_fps_unlock.log (resultado dos dois hooks).
Export de dados DF2UnlockCameraStats permite leitura da estrutura x86
em memória. Campos (DWORD/LONG, na ordem):
version, frames, eligibleFrames, rawMessages, adjustedFrames, dx, dy,
nativeYaw, visualYaw, nativePitch, visualPitch, rawVerified, status.
Status: 0 não iniciou; 1 estado/foco não elegível; 2 Netsock não
verificada; 3 raw não inicializado ou patch de consumo incompatível;
4 WndProc incompatível; 5 elegível.
Frames são contados no render normal, adjustedFrames somente quando
os deltas reais pendentes diferem de zero. Não são registrados inputs
em arquivo ou enviados pela rede pelo patch.

## Verificação
MSVC x86: compilado. Proxy: exports 1 e 4 e chamada DllCanUnloadNow.
10.000 testes da matemática de escala normal e zoom, limites de pitch.
Assinaturas de scheduler, call de render e produtor/consumidor Raw Input
conferidas contra os binários instalados.
Não houve execução de gameplay com a Etapa 2. A compatibilidade real
do Raw Input, estabilidade, sensibilidade e zoom precisam de teste.
