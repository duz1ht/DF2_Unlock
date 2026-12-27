# DF2 FPS Unlock - Etapa 1 V2
A inspeção ao vivo mostrou que  a WINMM.dll carregada era a do Windows, e os
bytes do scheduler estavam intactos. Esta versão usa dplayx.dll, importada
diretamente por Df2.exe nos ordinais 1 e 4. A lógica do patch é a mesma;
a inicialização ocorre ao carregar o proxy, não depende de chamada WinMM.

Com o DF2 encerrado, retire a winmm.dll experimental anterior da pasta do
jogo (não remova nenhuma DLL do Windows). Copie dplayx.dll e o INI para
E:\Novalogic\Delta Force 2 EVO. Reinicie o jogo e entre em uma missão offline.
O log df2_fps_unlock.log deve informar DPLAYX proxy loaded e o resultado
da verificação de assinaturas. Para desativar, UnlockFPS=0 e reinicie.
O proxy é específico do DF2, não um substituto universal da DPLAYX do
Windows. Não distribui o binário da Microsoft nem modifica a Netsock.dll.

Verificado: compilação x86, ordinais 1 e 4, chamada encaminhada de
DllCanUnloadNow. A biblioteca real é carregada por caminho absoluto.
Ainda não validado: carregamento automático no DF2 e FPS em gameplay.
