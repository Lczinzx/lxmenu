# lxmenu — revisão de sincronização e validação de rede

Versão experimental para GTA V Online Enhanced, Windows x64. Reúne as correções locais posteriores à build-12. Versões anteriores permanecem disponíveis.

**NAT e permanência com amigos ainda não têm correção comprovada no GTA.** Esta versão corrige defeitos do cliente; não deve ser apresentada como solução certificada da queda periódica ou como novo bypass de heartbeat.

## Correções

- Validação do tamanho, do cabeçalho e do corpo antes de copiar comandos de controle da rede para o buffer local. Dados truncados, incompatíveis com a capacidade local e mensagens na direção delegada seguem intactos ao receptor original. Respostas existentes para entradas válidas são preservadas, incluindo o tratamento anterior de corpo vazio.
- Confirmação de eventos (ACK) revalida índice e identidade dos participantes após callbacks, evitando escrita com jogador ausente, índice inválido ou slot reutilizado.
- Escritas aninhadas da sincronização restauram o contexto anterior de objeto e destinatário.
- Recarga das tabelas de funções nativas retira o registro antigo antes da reconstrução e registra a nova tabela. Limpeza respeita tamanho, endereço e propriedade das entradas, e é idempotente.
- Interface compacta ajustada no renderizador nativo, com controles alinhados e fontes explícitas. IDs e callbacks existentes preservados; o exemplo visual usa dados simulados.
- Requisições HTTP de transações deixam de ser redirecionadas. Compras grátis preserva cestas de fichas do cassino. Limpeza dos caça-níqueis valida a identidade do script após esperas. Isso não certifica correção do aviso de inventário do caixa.
- O editor de nível mantém o pedido diferido anterior e acrescenta uma tentativa experimental nesta sessão: uma gravação de RP ativo, seguida de conferência nas estatísticas e no estado da sessão. Não troca de sessão automaticamente. Efeito real, desbloqueios e persistência não certificados.

## Validação e limites

Compilação x64 e testes offline com chamadas GTA simuladas. O workflow acrescenta a contagem aprovada às notas publicadas. Nenhum GTA foi aberto ou DLL injetada nesta revisão.

O teste relatado pelo usuário ainda corresponde à build-12; as correções locais desta versão não tiveram validação no PC do GTA. O alerta de NAT não foi ocultado, e não foram importados bytes ou métodos privados de outros menus. A [documentação da base](https://github.com/YimMenu/YimMenuV2#common-issues) continua descrevendo falha de heartbeat com anfitriões legítimos.

O catálogo de funções permanece parcial; não há garantia de 100% de funcionamento, estabilidade ou salvamento. Consulte o [estado das funções](https://github.com/Lczinzx/lxmenu/blob/main/docs/STATUS.md).

Arquivos: lxmenu.dll e SHA256SUMS.txt. Código-fonte correspondente na tag da release. Encerre o jogo antes de trocar de DLL para evitar reutilizar o estado da anterior.
