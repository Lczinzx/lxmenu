# Estado do lxmenu

O alvo é **GTA V Online Enhanced em Windows x64**. Esta é uma versão personalizada independente.

| Área | Estado |
| --- | --- |
| Interface em português e tema vermelho/preto | Compilados; prévia testada |
| Editor de trajes e campos numéricos | Correções cobertas por testes offline |
| Sete atributos do personagem em 100 | Comandos implementados; efeitos e persistência no GTA pendentes de teste |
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

As 104 verificações offline cobrem validação de trajes, estados numéricos e booleanos, listas, seleção de atributos requisições de dinheiro e o comando real de sessão normal de amigos, com chamadas do jogo simuladas. Chamadas ao GTA são simuladas. Um contexto ImGui real verifica IDs de controles. A suíte não abre nem injeta a DLL no GTA.

Compilação e testes offline não comprovam permanência em uma sessão, compatibilidade com toda atualização do jogo ou salvamento na conta. Quando FSL está presente, progressão pode ficar no armazenamento local, conforme a documentação da base.

## Restauração de opções

Cada opção booleana passa a usar um único processamento pendente. Os callbacks de ativação e restauração são serializados, mudanças rápidas convergem para o último estado solicitado e uma restauração não é executada antes de existir um estado aplicado. A prontidão considera o término dos callbacks. O bloqueio de estado não é mantido durante callbacks que podem ceder execução.

A suíte reproduziu a regressão na implementação anterior com fila LIFO e verificou a correção, incluindo uma alteração da interface durante um callback em execução. Corrigidos também o uso da lista atual de teclas bloqueadas ao criar atalhos e a inicialização do buffer de nomes de teclas. Não foi aberto o GTA.
