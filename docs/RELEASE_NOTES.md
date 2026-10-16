# lxmenu — validação do cache e diagnóstico de nível

Versão experimental para GTA V Online Enhanced, Windows x64. Revisão sobre a build-20; publicação depende do CI e da conferência do pacote.

## Revisão atual

- Valida endereços e bytes de assinaturas em cache antes de usá-los. Uma entrada inválida ou obsoleta dispara nova busca, sem encaminhar o endereço rejeitado ao consumidor.
- Evita acessar páginas sem leitura e preserva assinaturas válidas que cruzam regiões legíveis. Mantém a janela de busca histórica.
- Resolve as assinaturas da etapa de atributos antes de aplicar as três alterações já existentes, com os mesmos endereços e valores.
- Mantém a busca Lua em memória separada do cache de inicialização.
- Acrescenta um diagnóstico final da tentativa de nível na sessão, diferenciando gravação recusada, ausência de estado e gravação aceita sem efeito observado. Não altera o método de gravação, não repete pedidos nem troca a sessão.

**Resultado conhecido do nível:** o usuário informou que a tentativa experimental não teve efeito. O diagnóstico adicional não constitui uma correção de nível instantâneo.

Validação local: **1.264 verificações em 66 executáveis** e compilação x64 aprovadas. Os testes não abrem o GTA nem comprovam estabilidade online ou salvamento. Incluem 33 verificações do scanner de produção, com páginas reais do Windows e módulo/cache simulados.

## Diagnósticos de conexão preservados

**NAT e quedas com amigos continuam sem correção comprovada no GTA.** O log recebido registra perda dos pares, sem motivo detalhado. Não foi aplicado um ajuste de rede por suposição nem um novo bypass.

## O que muda

- Eventos de conexão: contadores dos códigos existentes de erro (2), fechamento (3), limite de banda (6), falta de memória (7) e mensagens de expulsão observadas. Contagem no receptor com armazenamento fixo e atômico, sem escrita em disco ou chamadas nativas na thread de rede.
- Diagnóstico de NAT: aviso nativo de NAT restrito, NAT local bruto quando disponível, preferência de relay e uso de relay para o anfitrião remoto válido/conectado. Valores indisponíveis são distintos de falso/zero. Não altera NAT, portas, firewall, autenticação ou pacotes e não esconde o aviso.
- Conta/rede: estados separados de login, Online, cloud e credenciais, sem confundir o painel Social Club fechado com conta desconectada.
- Perda de sessão: nova linha com observação de perda dos pares/encerramento, contagem anterior e duração da sessão anterior. Corrige a lacuna de diagnóstico que apagava a duração ao registrar sessão inativa. O cronômetro do monitor permanece separado do tempo na sessão.
- Identificação: revisão do código e versões do jogo/Online no log de inicialização.

Os contadores são cumulativos desde o carregamento da DLL e os estados são amostrados no máximo uma vez por segundo. Não há nomes de jogadores, IDs Rockstar ou IPs nesses novos registros. Nenhum corpo de evento de conexão com layout desconhecido é interpretado. Os callbacks, filtros e decisões de rede da build-16 permanecem; só foram acrescentadas observações.

**Limite do motivo:** quando as estruturas disponíveis não informam um motivo detalhado, o log escreve `reason=not_reported` / `detail_reason=not_exposed`. Um evento de conexão fechada, uma mensagem de expulsão ou um aviso de NAT não é, por si só, prova da causa. Essa versão não promete identificar toda desconexão nem resolver a falha de heartbeat.

## Teste solicitado

Feche o GTA antes de substituir a DLL. Reproduza a entrada na sessão com amigos e aguarde o aviso ou separação. Depois feche normalmente e copie `%APPDATA%\lxmenu\cout.log` antes de abrir novamente. A opção **Registrar diagnóstico de sessão** vem ativada por padrão; se tiver sido desativada, reative-a no menu.

## Verificação

Testes offline de concorrência, limites de índice, dados ausentes, preservação das leituras, ausência de alteração dos campos NAT e limitação da frequência do adaptador real. O cenário do log recebido é reproduzido para distinguir 3min05 na sessão de quase cinco minutos no monitor. O workflow acrescenta a contagem aprovada e o commit de origem abaixo.

Nenhum GTA foi aberto ou DLL injetada nesta revisão. O erro do caixa do cassino, nível instantâneo/salvamento e permanência com amigos não foram certificados. As versões anteriores permanecem disponíveis.

Arquivos: `lxmenu.dll`, `SHA256SUMS.txt`; avisos obrigatórios e relatório offline acompanham a versão após a conferência da publicação. Código-fonte correspondente na tag.
