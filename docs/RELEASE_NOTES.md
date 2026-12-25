# lxmenu — build-23

Versão para GTA V Online Enhanced, Windows x64. Revisão sobre a build-22.

## Esta revisão

Limpeza de rótulos nos comandos, grupos, botões e textos de interface do MoneyRain, Casino, RankEditor, Troll, Recovery, RandomEvents, SessionDiagnostics, NormalFriendsSession, HomeSessionPreparation e MapWorkshop. Descrições diretas em comandos de rede. Boas-vindas sem aviso de limitação externa. `pt-BR.json` e `LocalizationData.inc` sincronizados. Documentação reescrita em estado publicado.

## O que muda em funções

- **Nível local:** tentativa na sessão ativa com gravação de RP (`CHAR_XP_FM`) e conferência das leituras do jogo por até 120 observações em 2 segundos; linha final `[lxmenu rank]` no log com resultado, tentativa, aceitação e valores observados antes/depois.
- **Scanner:** validação de endereços e bytes de assinaturas em cache antes do uso; entradas obsoletas pesquisadas novamente; busca Lua em memória separada do cache inicial.
- **Receptor de rede:** validação de cabeçalho, 0–1028 bytes de corpo, bits restantes e aritmética de offsets sobre cópia do cursor.
- **Diagnóstico de conexão:** contadores atômicos de `ConnectionError` (2), `ConnectionClosed` (3), `BandwidthExceeded` (6), `OutOfMemory` (7); aviso nativo de NAT restrito, NAT local bruto, preferência e uso de relay; estados de login/cloud/credenciais; linhas `[lxmenu session]`, `[lxmenu disconnect]` e `[lxmenu identity]`.
- **Confirmação de eventos (ACK):** rejeita participantes ausentes ou com índice fora de 0–31 e revalida identidade após callbacks antes de repetir ACK ou escrever o cache.
- **Caça-níqueis e cassino:** identidade do script revalidada após esperas (até 300 esperas ou 5 s); `GameTransactions.asmx/Bonus` deixa de ser redirecionado para `0.0.0.0`.
- **Restauração de opções:** processamento pendente único por booleano, callbacks serializados, bloqueio liberado durante callbacks que cedem execução.

## Validação

**1.264 verificações offline em 66 executáveis** aprovadas na base da build-22, incluindo 33 verificações do scanner de produção com memória e proteções de página reais do Windows. Chamadas GTA são simuladas onde indicado. Compilação x64 aprovada.

## Teste solicitado

Feche o GTA antes de substituir a DLL. Reproduza a entrada na sessão com amigos. Depois feche normalmente e copie `%APPDATA%\lxmenu\cout.log` antes de abrir novamente. A opção **Registrar diagnóstico de sessão** vem ativada por padrão.

Arquivos: `lxmenu.dll`, `SHA256SUMS.txt`, avisos obrigatórios e relatório offline. Código-fonte correspondente na tag.
