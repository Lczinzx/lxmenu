# Estado do lxmenu

O alvo é **GTA V Online Enhanced em Windows x64**. Esta é uma versão personalizada independente.

## Revisão do cache e diagnóstico de nível — 16/10/2026

A base de comparação desta revisão é a **build-20**. Consulte a [release e seus arquivos](https://github.com/Lczinzx/lxmenu/releases) para confirmar qual compilação foi publicada; os resultados locais abaixo não substituem a aprovação do CI.

O scanner passa a validar cada assinatura armazenada antes de encaminhar o endereço ao consumidor: limites da imagem PE, páginas legíveis e correspondência dos bytes fixos. Entradas obsoletas são pesquisadas novamente. Endereços válidos dentro da imagem continuam aceitos mesmo além da janela histórica de busca; essa janela não foi ampliada. As três alterações de atributos já existentes são aplicadas somente depois que todas as assinaturas da etapa foram resolvidas, preservando seus endereços e valores. A busca de memória feita por Lua usa a memória atual e não lê nem altera o cache de inicialização.

O usuário relatou que **Tentar aplicar nesta sessão (experimental)** não mudou o nível. A revisão acrescenta uma linha final `[lxmenu rank]` com resultado, tentativa/aceitação da gravação e valores observados antes/depois, sem IDs de conta ou jogadores. Não acrescenta gravações, novas tentativas ou troca automática de sessão. Nível instantâneo e persistência continuam sem correção comprovada.

A candidata já passou por **1.264 verificações offline em 66 executáveis**, incluindo 33 verificações do scanner de produção com memória e proteções de página reais do Windows; módulo/cache e chamadas GTA são simulados onde indicado. Compilação x64 aprovada. Não houve execução ou injeção da DLL no jogo. O defeito de cache foi reproduzido offline; sua relação com o NAT ou as quedas relatadas não foi demonstrada.

## Diagnóstico ampliado após a build-16 — 16/10/2026

O primeiro log real registra a perda dos outros jogadores às 15:34:49: de 12 para 1, com troca para anfitrião local. Isso ocorreu aos 185.140 ms da sessão observada, embora o monitor estivesse ativo havia 299.671 ms. O arquivo não informa o motivo da separação ou o diagnóstico de NAT. O horário de compilação é compatível com a publicação recente, mas o banner antigo não identifica tag/commit.

A nova instrumentação mantém as decisões e o encaminhamento existentes. No receptor de rede, apenas incrementa contadores atômicos de `ConnectionError` (2), `ConnectionClosed` (3), `BandwidthExceeded` (6), `OutOfMemory` (7) e mensagens `KickPlayer` observadas. Esses contadores são cumulativos desde o carregamento da DLL, não identificam um jogador e não provam a causa de uma queda. O receptor original continua recebendo os mesmos eventos, argumentos e pacotes que recebia anteriormente. Não lê corpos de eventos de conexão com layout desconhecido.

A amostragem no script, limitada a uma vez por segundo, acrescenta aviso nativo de NAT restrito, valor bruto do NAT local quando disponível, preferência de relay, uso de relay para anfitrião remoto válido/conectado e estados de login/cloud/credenciais. `host_relay=-1` significa informação indisponível; `local_nat_available=false` não deve ser interpretado como um tipo de NAT. Não há mapeamento presumido do enum bruto. `social_club` continua significando o painel aberto, não estado da conta. Não executa sondas externas, não altera NAT, portas, firewall ou pacotes e não oculta o aviso.

As linhas `[lxmenu disconnect]` identificam **observações** de perda dos pares ou encerramento, com a contagem anterior e duração preservada da sessão. Quando a API disponível não expõe o motivo detalhado, o registro informa `reason=not_reported` / `detail_reason=not_exposed`; isso não é uma nova função que garanta a causa exata. As linhas `[lxmenu identity]` passam a identificar a revisão do fonte e as versões do jogo e do Online que a base lê.

Validação local: **1.226 verificações offline em 65 executáveis** aprovadas, incluindo o adaptador real de diagnóstico com nativas simuladas, concorrência dos contadores e reprodução da sequência do log recebido. A compilação da DLL e o CI são reportados nas notas publicadas. A instrumentação ainda não foi testada no GTA. **O log anterior não demonstrou um defeito de rede específico a corrigir: NAT e permanência com amigos continuam sem solução comprovada; nenhum novo bypass ou ajuste especulativo foi acrescentado.**

## Histórico até a build-16

### Revisões posteriores à build-12 — 16/10/2026

A revisão mais recente valida comandos de controle antes de copiar o corpo recebido: cabeçalho completo, tamanho de 0 a 1028 bytes, bits restantes e aritmética de offsets. Inspeção ocorre sobre uma cópia do cursor. Entradas fora da capacidade local, truncadas ou na direção delegada seguem para o receptor original com o frame intacto. O tratamento existente de entradas válidas foi preservado. Compilação x64 e **1.198 verificações offline em 64 executáveis** aprovadas, incluindo 27 verificações do novo leitor com `datBitBuffer` real. Isso corrige um defeito de limites do cliente, sem comprovar a causa do NAT ou da queda de cinco minutos.

O usuário confirmou que seu último teste foi com a build-12 do GitHub. As revisões abaixo ainda não tiveram execução confirmada no PC do GTA. A publicação experimental reúne essas correções e mantém os limites explícitos; o resultado da compilação publicada consta no workflow e nas notas da release.

A candidata seguinte adiciona **Tentar aplicar nesta sessão (experimental)**. É uma tentativa por nativa de RP ativo (`CHAR_XP_FM`), com uma única gravação e conferência das estatísticas e do nível/RP ativos da sessão. Preserva o método diferido anterior; não troca de sessão, não grava globals de rank nem usa o retorno da nativa como confirmação de nível. Conta/personagem/sessão são revalidados antes da gravação e durante até 120 observações em uma janela de dois segundos. Informa resultado não confirmado se o jogo não atualizar os estados. Compilação x64 e **1.171 verificações offline em 63 executáveis** aprovadas; o comportamento real dessa tentativa no Enhanced e o salvamento na conta ainda não foram validados. Não constitui correção certificada de nível instantâneo, desbloqueios, NAT ou desconexões.

A revisão profunda seguinte corrige a confirmação de eventos de rede (ACK): rejeita participantes ausentes ou com índice fora de 0–31 e revalida índice/identidade após callbacks, antes de repetir ACK ou escrever o cache. Isso evita escrita com índice inválido ou referente a outro participante. O teste inclui o fonte real e reproduz a falha anterior; os 29 casos novos cobrem saída, migração/reutilização de slot e preservação dos ACKs válidos. Compilação x64 e **1.143 verificações offline em 62 executáveis** aprovadas. A relação desse defeito com o NAT ou a queda periódica não foi observada.

O editor de nível continua usando `CHAR_SET_RP_GIFT_ADMIN`, um pedido diferido. A revisão corrigiu os textos do painel para informar esse limite; não implementou nível instantâneo. A rotina ativa identificada em scripts públicos pertence a 1158.13 e não foi portada por suposição ao jogo atual. Permanência com amigos, NAT, nível instantâneo e persistência continuam sem certificação no GTA.

A revisão seguinte preserva o contexto de objeto e destinatário quando chamadas de escrita da sincronização são aninhadas. Antes, a chamada interna apagava o contexto da externa; agora um escopo restaura o estado anterior ao sair, também em exceções. O teste usa `NodeHooks.cpp` e `WriteSyncTree.cpp` reais com o jogo simulado: falha no código anterior e passa após a correção. Compilação x64 e **1.114 verificações offline em 61 executáveis** aprovadas. A ocorrência de chamadas aninhadas na sessão do usuário e sua relação com NAT/queda de cinco minutos não foram demonstradas; não constitui correção certificada das sessões.

A revisão local mais recente também corrige a recarga das tabelas de funções nativas dos scripts: restaura e retira o registro antigo antes da inicialização do jogo, registra a nova tabela e limita a limpeza à tabela capturada e aos slots ainda pertencentes ao menu. Limpeza repetida passa a ser idempotente; tabelas ausentes ou substituídas não recebem cópias antigas. Compilação x64 e **1.102 verificações offline em 60 executáveis** aprovadas, incluindo 17 verificações novas e uma reprodução da falha no código anterior. Interceptação virtual e chamadas do jogo são simuladas nesses testes. Isso corrige um defeito do cliente; a relação com NAT e desconexão após cinco minutos permanece sem comprovação no GTA.

Correções locais na interface compacta, no encaminhamento HTTP e no ciclo dos caça-níqueis. A função Compras grátis passa a preservar integralmente as cestas de compra/venda de fichas, sem zerar preço nem adicionar cupom. O hook HTTP deixa de redirecionar requisições `GameTransactions.asmx/Bonus` para `0.0.0.0`. A limpeza dos caça-níqueis valida a identidade do script após esperas e termina em até 300 esperas ou cinco segundos, sem escrever em scripts substituídos ou encerrados.

Compilação x64 e **1.085 verificações offline em 59 executáveis** aprovadas. Os testes novos reproduzem falhas anteriores e preservam os caminhos válidos; chamadas GTA são simuladas. O usuário esclareceu que **“Inventário indisponível” ocorre no caixa ao trocar fichas por dinheiro**, sem FSL. A correção dos caça-níqueis é separada desse relato. Não foi comprovado que os patches resolvem o crédito no caixa: a exclusão de fichas só altera o comportamento quando Compras grátis está ativo.

**NAT e desconexão após cinco minutos permanecem sem solução comprovada.** Não foram ocultados alertas, alterado o tipo de NAT ou acrescentado um bypass de heartbeat. A build-12 e os binários anteriores permanecem preservados. O desenho nativo demonstrativo não é uma captura do GTA.

## Expansão experimental build-12

Esta versão acrescenta nível específico local, torque configurável, filtros de jogadores salvos e correções no banco de presença, no bytecode, na recarga de scripts e nos eventos. Compilação x64 e 1.045 verificações offline em 55 executáveis passaram; chamadas GTA são simuladas. Veja as [notas da versão](RELEASE_NOTES.md). O aviso de NAT e as quedas relatados na build-10 continuam sem solução comprovada no jogo. Veja também o [mapa das funções e limites](FEATURES.md).

| Área | Estado |
| --- | --- |
| Interface em português e tema vermelho/preto | Compilados; prévia testada |
| Editor de trajes e campos numéricos | Correções cobertas por testes offline |
| Sete atributos do personagem em 100 | Comandos implementados; efeitos e persistência no GTA pendentes de teste |
| Nível específico local de 1 a 8000 | Pedido único com personagem/conta/sessão capturados; cálculo e despacho testados offline; efeito no Enhanced e persistência não confirmados |
| Torque de 20% a 180% | Por quadro, desativado por padrão; motorista, motor e controle local verificados; física real no GTA não certificada |
| Jogadores salvos | Busca/filtros/ordenação, cópias e gerações; presença e persistência cobertas por testes offline |
| Sessões com usuários compatíveis | Opção disponível; desativada por padrão em instalações novas |
| Preparar entrada pelo Home/Social Club | Observação do overlay implementada e testada offline; funcionamento dentro do GTA pendente |
| Sessões convencionais protegidas | Queda por heartbeat continua sendo uma limitação documentada da base |
| Chuva de dinheiro | Experimental; criação remota e crédito na conta não confirmados |
| RP para outros jogadores | Não implementado |

## Sessões

Em instalações novas, **Rede → Simulação de dados → Entrar apenas em sessões compatíveis** começa desativado. Configurações antigas são preservadas. A mudança anterior que ativava essa opção por padrão foi revertida.

**Rede → Sessão → Entrar → Criar sessão normal de amigos** desativa a busca exclusiva e a entrada rápida, espera até dois segundos pelos callbacks de restauração e solicita uma sessão fechada de amigos. Preferências desativadas ficam salvas; não são reativadas dentro da sessão. Para entrar na sessão criada por um amigo, deixe **Entrada normal em sessão de amigo** marcada nos campos de nome/ID Rockstar e pressione Entrar. O mesmo preparo é aplicado a esse caminho; o nome/ID é capturado no clique. A ação não inicia outra transição se houver uma em andamento. Não autentica heartbeat e não comprova que jogadores normais poderão permanecer na sessão.

**Entrada pelo Home/Social Club:** com **Preparar entrada pelo Home** ativado em Rede → Sessão → Entrar, abrir o overlay dispara o preparo normal uma vez. A opção começa ativada quando não há preferência salva. A implementação observa `HUD::IS_SOCIAL_CLUB_ACTIVE()`, preserva convites e seleção da sessão pelo GTA e não inicia outra sessão. Se uma transição já estiver ativa, preserva as configurações; fechar e reabrir o overlay permite um novo preparo. Manter o overlay aberto não reaplica configurações a cada frame.

Isso não é uma correção de permanência para públicas ou sessões normais de amigos com BattlEye desligado. Alterar o caminho de entrada não substitui o heartbeat exigido pelo anfitrião.

Esse modo prioriza usuários compatíveis no matchmaking. Não é uma correção universal de conexão e não autentica o heartbeat exigido por anfitriões convencionais.

## O que os testes comprovam

As verificações offline cobrem validação de trajes, estados numéricos e booleanos, coordenadas, cores, listas, seleção de atributos, requisições de dinheiro e o comando real de sessão normal de amigos, com chamadas do jogo simuladas. Um contexto ImGui real verifica IDs de controles e clique de botão. Há regressões para callbacks de comandos removidos e ordem das ações no editor de trajes. A suíte não abre nem injeta a DLL no GTA.

Compilação e testes offline não comprovam permanência em uma sessão, compatibilidade com toda atualização do jogo ou salvamento na conta. Quando FSL está presente, progressão pode ficar no armazenamento local, conforme a documentação da base.

## Restauração de opções

Cada opção booleana passa a usar um único processamento pendente. Os callbacks de ativação e restauração são serializados, mudanças rápidas convergem para o último estado solicitado e uma restauração não é executada antes de existir um estado aplicado. A prontidão considera o término dos callbacks. O bloqueio de estado não é mantido durante callbacks que podem ceder execução.

A suíte reproduziu a regressão na implementação anterior com fila LIFO e verificou a correção, incluindo uma alteração da interface durante um callback em execução. Corrigidos também o uso da lista atual de teclas bloqueadas ao criar atalhos e a inicialização do buffer de nomes de teclas. Não foi aberto o GTA.

## Diagnóstico das quedas

Em **Rede → Sessão → Entrar → Registrar diagnóstico de sessão**, a opção começa ativada quando não há preferência salva. Registra linhas `[lxmenu session]` em `%APPDATA%/lxmenu/cout.log`, com os estados da sessão, transição, Social Club, anfitrião local, número de jogadores, índice do anfitrião e estado/prontidão das opções de entrada.

Amostras são lidas uma vez por segundo. Mudanças geram registros; períodos estáveis geram um resumo a cada minuto. `observed_session_ms` mede o tempo desde que a sessão ativa começou a ser observada, e não a idade real de uma sessão que já existia antes de carregar a DLL. Não são incluídos nomes, IDs Rockstar ou endereços de rede nessas linhas.

O diagnóstico não modifica a conexão, não tenta reconectar e não identifica sozinho a causa da queda. Sem logs reais do GTA, heartbeat é uma hipótese compatível com a limitação documentada, não um diagnóstico comprovado deste caso. A revisão das rotinas pesquisadas não encontrou uma saída automática do lxmenu a cada cinco minutos: o valor de 300000 ms em NoIdleKick pertence a um aviso de inatividade, e NETWORK_BAIL no menu de depuração depende de clique.

O preparo normal também foi corrigido para abortar se as opções forem alteradas enquanto aguarda callbacks. Isso evita iniciar uma entrada com a configuração normal cancelada durante a espera.

## Revisão antes de publicar

A revisão offline foi concluída e a publicação experimental foi autorizada. Pushes e pull requests compilam e testam, sem criar uma release automaticamente. A publicação exige execução manual com `publish=true` em `main`, depois da revisão. Releases existentes não são sobrescritas.

Corrigidos carregamento parcial de coordenadas/cores inválidas, ordem de atualização antes do callback, cópia delimitada de nomes de conta, callbacks pendentes de comandos removidos, ações invertidas no editor de trajes, duração dos rótulos/callbacks de botões e uma condição impossível no aviso de jogador online. A proteção de callbacks pendentes não sincroniza destruição concorrente com callbacks já em execução.

Permanência em públicas e sessões de amigos, efeitos das funções no jogo e compatibilidade com a versão instalada continuam exigindo validação no GTA. Nenhuma aprovação offline representa certificação de funcionamento total.

## Região de busca e entradas pendentes

As opções de sessões compatíveis e simulação de região passam a compartilhar a captura da região original. Cada opção mantém suas escritas habituais; ao desativar uma, a outra opção ativa continua valendo. Quando ambas estão desativadas, a região original é restaurada independentemente da ordem de ativação. O preparo pelo Home preserva a preferência independente de simulação de região.

Uma solicitação nova de entrada cancela o alvo específico anterior. Respostas atrasadas de consultas por ID não substituem a escolha mais recente; a consulta assíncrona termina antes de liberar seus dados. O alvo é consumido uma única vez, com o fallback original preservado. Falhas ao despachar a transição ou acessar o global de entrada descartam o alvo pendente e exibem um aviso. Pedidos por ID durante outra transição são rejeitados sem cancelar o alvo válido em andamento.

Os testes reproduzem os defeitos na build-8 e verificam as correções, incluindo 648 combinações de região/ordem e os caminhos existentes de entrada e chamadas de script. Essas correções tratam falhas de estado identificadas no código. A relação delas com o aviso de NAT Strict observado pelo usuário continua sem comprovação no GTA; o alerta não foi ocultado nem o tipo de NAT alterado.
