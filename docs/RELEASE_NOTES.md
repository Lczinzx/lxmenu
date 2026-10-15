# lxmenu build-12 — nível específico e revisão de scripts

Versão experimental para GTA V Online Enhanced, Windows x64. Reúne as expansões locais 5 e 6, preservando as versões anteriores.

## Novidades

- **Progresso → Nível do personagem**: campo de 1 a 8000, conversão para RP e leitura do personagem ativo. O pedido captura personagem, conta, sessão e valor no clique, expira após cinco segundos e faz no máximo uma gravação. Aceitação da nativa é exibida separadamente da confirmação do nível pelo jogo. O multiplicador de RP anterior permanece disponível.
- **Veículo → Desempenho do veículo**: torque entre 20% e 180%, desligado por padrão, com opção de aplicar somente ao acelerar. Atua por quadro em carros, motos e quadriciclos, exigindo motorista, motor ligado e controle local. Não grava limites de velocidade nem tabelas de handling.
- **Rede → Jogadores salvos**: busca por trecho/palavras sem diferenciar acentos, busca por ID, filtros online/acompanhados e ordenação por estado, nome e ID.

## Correções de estabilidade

- Banco de jogadores salvos com cópias protegidas e gerações: respostas antigas não alteram registros removidos, recriados ou com ID trocado. Exclusões passam a ser salvas; gravação usa substituição atômica e backup. Presença valida tipos, limites e campos de missão.
- Entrada rápida retorna ao comportamento original quando os globais necessários estão indisponíveis, preservando os demais critérios.
- Correção de cópia e acesso ao bytecode em páginas de 16 KiB, leitura/escrita entre páginas e limites da busca de assinaturas. Posição zero é válida; assinaturas vazias são tratadas.
- Cache de patches invalidado ao trocar/recarregar o programa. Chamadas aninhadas da VM restauram os blocos do programa correspondente. Limpeza conectada ao hook de destruição já existente.
- Eventos aleatórios usam leituras e ações na fibra de script, valores capturados no clique, validação de identidade/transição e expiração. Ponteiros são consultados novamente após espera; conversão de minutos recusa overflow.
- O ajuste de coordenadas rápidas dos eventos deixou de ser aplicado automaticamente na construção da interface. Agora é uma opção experimental, desligada por padrão, limitada ao evento selecionado e restaurada ao desativar ou abandonar o contexto observado.

## Validação e limites

Compilação x64 e **1.045 verificações offline em 55 executáveis aprovadas**. A suíte completa foi compilada; após corrigir a conversão de coordenadas do teleporte, o teste afetado foi recompilado e os 55 executáveis foram reexecutados. Os testes simulam chamadas GTA; nenhum jogo foi aberto nem a DLL injetada nesta revisão. Auditoria de registros e referências sem erros, duplicatas ou colisões; 650 referências anteriores da interface preservadas em ordem.

**NAT restrito e quedas de sessão continuam sem solução comprovada no GTA.** As correções acima tratam defeitos reproduzíveis do código; a relação deles com o aviso não foi demonstrada. O alerta não foi ocultado, e não foram adicionados novos bypasses de anticheat ou heartbeat. A [documentação técnica da base](https://github.com/YimMenu/YimMenuV2/blob/enhanced/README.md#common-issues) continua registrando a limitação de permanência com anfitriões protegidos.

O editor de nível ainda precisa de validação no Enhanced para efeito real, redução de nível, nível 1 com zero RP e persistência. Uma nativa aceitar o pedido não comprova salvamento na conta.

O catálogo de referência Aurora/Scooby é parcial. Handling completo, prévia 3D, XML com veículos/personagens/anexos e automações completas de cassino permanecem pendentes. RP para terceiros não está implementado; dinheiro para terceiros é experimental. Veja o [mapa das funções](https://github.com/Lczinzx/lxmenu/blob/build-12/docs/FEATURES.md). Importação XML continua limitada a objetos locais; remova-os antes de descarregar a DLL. Descarregamento global e consumidores legados de jogadores não estão certificados.

Arquivos: `lxmenu.dll`, `SHA256SUMS.txt` e `offline-results.txt`. O código-fonte correspondente fica na tag desta release. Antes de testar outra DLL, encerre e reabra o jogo para evitar reutilizar o estado da anterior.
