# Estado do lxmenu

O alvo é **GTA V Online Enhanced em Windows x64**. Esta é uma versão personalizada independente.

## Publicação

Pushes e pull requests compilam e testam no workflow `build-release.yml`. A publicação de release exige execução manual com `publish=true` em `main`. Releases existentes não são sobrescritas. Falhas de compilação ou testes impedem a publicação daquela execução.

## Scanner e cache

O scanner valida cada assinatura armazenada antes de encaminhar o endereço ao consumidor: limites da imagem PE, páginas legíveis e correspondência dos bytes fixos. Entradas obsoletas são pesquisadas novamente. Endereços válidos dentro da imagem continuam aceitos mesmo além da janela histórica de busca. As alterações de atributos são aplicadas somente depois que todas as assinaturas da etapa foram resolvidas, preservando seus endereços e valores. A busca de memória feita por Lua usa a memória atual, sem ler nem alterar o cache de inicialização.

## Nível local

Comando **Nível específico** em Recovery/RankEditor: campo de 1 a 8000, identificação do personagem ativo, tabela/fórmula de RP e dois modos de aplicação. O **pedido diferido** usa `CHAR_SET_RP_GIFT_ADMIN` capturando conta/personagem/sessão antes do envio. A **tentativa na sessão ativa** usa a nativa de RP ativo (`CHAR_XP_FM`), com uma gravação única e conferência das estatísticas e do nível/RP da sessão por até 120 observações em 2 segundos. Revalida conta/personagem/sessão antes da gravação. Não troca de sessão automaticamente. Linha final `[lxmenu rank]` no log com resultado, tentativa, aceitação e valores observados antes/depois, sem IDs de conta ou jogadores.

## Sessões

Em instalações novas, **Rede → Simulação de dados → Entrar apenas em sessões compatíveis** começa desativado. Configurações antigas são preservadas.

**Rede → Sessão → Entrar → Criar sessão normal de amigos** desativa a busca exclusiva e a entrada rápida, espera até dois segundos pelos callbacks de restauração e solicita uma sessão fechada de amigos. Preferências desativadas ficam salvas. Para entrar na sessão criada por um amigo, deixe **Entrada normal em sessão de amigo** marcada nos campos de nome/ID Rockstar e pressione Entrar. O mesmo preparo é aplicado; o nome/ID é capturado no clique.

Em **Rede → Sessão → Entrar → Preparar entrada pelo Home**, abrir o Social Club dispara o preparo normal uma vez. A opção começa ativada quando não há preferência salva. Observa `HUD::IS_SOCIAL_CLUB_ACTIVE()`, preserva convites e seleção de sessão pelo GTA. Fechar e reabrir o overlay permite um novo preparo.

## Região de busca e entradas pendentes

As opções de sessões compatíveis e simulação de região compartilham a captura da região original. Cada opção mantém suas escritas habituais; ao desativar uma, a outra opção ativa continua valendo. Quando ambas estão desativadas, a região original é restaurada independentemente da ordem de ativação.

Uma solicitação nova de entrada cancela o alvo específico anterior. Respostas atrasadas de consultas por ID não substituem a escolha mais recente. O alvo é consumido uma única vez, com o fallback original preservado. Falhas ao despachar a transição ou acessar o global de entrada descartam o alvo pendente e exibem um aviso.

## Diagnóstico de sessão

Em **Rede → Sessão → Entrar → Registrar diagnóstico de sessão**, a opção começa ativada quando não há preferência salva. Registra linhas `[lxmenu session]` em `%APPDATA%/lxmenu/cout.log`, com os estados da sessão, transição, Social Club, anfitrião local, número de jogadores, índice do anfitrião e estado/prontidão das opções de entrada. Amostras são lidas uma vez por segundo. Mudanças geram registros; períodos estáveis geram um resumo a cada minuto.

Linhas adicionais: `[lxmenu disconnect]` registra observações de perda dos pares com contagem anterior e duração preservada da sessão; `[lxmenu identity]` identifica a revisão do fonte e as versões do jogo e do Online lidas pela base; `[lxmenu rank]` fecha o ciclo de uma tentativa de nível. Contadores atômicos de `ConnectionError` (2), `ConnectionClosed` (3), `BandwidthExceeded` (6), `OutOfMemory` (7) e mensagens `KickPlayer` observadas são cumulativos desde o carregamento da DLL.

## Restauração de opções

Cada opção booleana usa um único processamento pendente. Os callbacks de ativação e restauração são serializados; mudanças rápidas convergem para o último estado solicitado e uma restauração não é executada antes de existir um estado aplicado. A prontidão considera o término dos callbacks. O bloqueio de estado não é mantido durante callbacks que podem ceder execução.

## Receptor de rede

O receptor valida comandos de controle antes de copiar o corpo recebido: cabeçalho completo, tamanho de 0 a 1028 bytes, bits restantes e aritmética de offsets. Inspeção ocorre sobre uma cópia do cursor. Entradas fora da capacidade local, truncadas ou na direção delegada seguem para o receptor original com o frame intacto. O tratamento existente de entradas válidas é preservado.

## Confirmação de eventos de rede (ACK)

Rejeita participantes ausentes ou com índice fora de 0–31 e revalida índice/identidade após callbacks, antes de repetir ACK ou escrever o cache. Evita escrita com índice inválido ou referente a outro participante.

## Nativos e recarga

A recarga das tabelas de funções nativas dos scripts restaura e retira o registro antigo antes da inicialização do jogo, registra a nova tabela e limita a limpeza à tabela capturada e aos slots pertencentes ao menu. Limpeza repetida é idempotente; tabelas ausentes ou substituídas não recebem cópias antigas.

## Caça-níqueis e cassino

A limpeza dos caça-níqueis valida a identidade do script após esperas e termina em até 300 esperas ou 5 segundos, sem escrever em scripts substituídos ou encerrados. A função Compras grátis preserva integralmente as cestas de compra/venda de fichas, sem zerar preço nem adicionar cupom. O hook HTTP não redireciona `GameTransactions.asmx/Bonus` para `0.0.0.0`.

## Validação offline

**1.264 verificações em 66 executáveis**, incluindo 33 verificações do scanner de produção com memória e proteções de página reais do Windows; módulo/cache e chamadas GTA são simulados onde indicado. Compilação x64 aprovada.
