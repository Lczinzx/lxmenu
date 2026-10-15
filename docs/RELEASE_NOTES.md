# lxmenu build-11 — expansão experimental

Esta versão reúne as expansões locais 1 a 4 que ainda não estavam na build-10. Alvo: GTA V Online Enhanced, Windows x64.

## Novas funções

- Central com busca global, favoritos e recentes; perfis de opções, backup automático e desfazer alterações de traje.
- Estilo compacto opcional, editor Lua, biblioteca local de animações, visão noturna/térmica, HUD, radar e mira visual.
- Oficina de armas, componentes, munição, pinturas e arsenais locais; ferramentas do veículo e histórico de teletransporte local.
- Cura e colete configuráveis, desativados por padrão; importação de objetos locais de mapas XML, com limites e validação de texturas.

## Correções de estabilidade

- Leitura de pacotes truncados com limites e verificação de avanço, preservando o receptor original quando a análise não é válida.
- Coordenação dos pedidos de entrada: buscas atrasadas por nome/ID não substituem pedidos mais recentes; cancelamento durante o preparo é respeitado.
- Home descarta alvos antigos antes de iniciar uma transição e preserva transições já em andamento. Novo comando **Cancelar pedidos de entrada**; ele não desfaz uma transição já iniciada pelo GTA.
- Correções de seleção e identidade de jogadores, captura de nomes/IDs nos jogadores salvos, restauração do contexto de execução dos scripts, estados de comandos, perfis e ciclo de vida da busca opcional de sessões.

## Validação e limites

Compilação x64 e **797 verificações offline em 46 executáveis** aprovadas. Os testes simulam chamadas GTA; o jogo não foi aberto nem a DLL injetada nesta revisão. Código e DLL correspondem à candidata local expansão4, com os 209 arquivos de fonte alterados/novos conferidos por SHA-256 antes da publicação.

**O NAT restrito e as quedas de sessão continuam sem solução comprovada no GTA.** O relato confirmado do usuário se refere à build-10; esta candidata ainda não foi testada por ele. Os defeitos corrigidos são reproduzíveis offline, mas a relação deles com o aviso de NAT não foi demonstrada. Não foram adicionados novos bypasses de anticheat ou ocultação do alerta.

O catálogo Aurora/Scooby continua parcial. RP para terceiros não está implementado; dinheiro para terceiros permanece experimental. Importação XML suporta objetos locais, sem veículos/personagens/anexos; remova os objetos antes de descarregar a DLL. Revisão global do descarregamento e de consumidores legados de jogadores permanece pendente. Não há certificação de funcionamento total ou compatibilidade universal.

As versões anteriores permanecem disponíveis. Antes de testar outra DLL, encerre e reabra o jogo para não reutilizar o estado deixado pela anterior.

Arquivos de download: `lxmenu.dll`, `SHA256SUMS.txt` e `offline-results.txt`. O código-fonte correspondente está na tag desta release.
