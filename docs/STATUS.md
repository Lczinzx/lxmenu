# Estado do lxmenu

O alvo é **GTA V Online Enhanced em Windows x64**. Este projeto deriva do YimMenuV2 e não é uma versão oficial da base.

| Área | Estado |
| --- | --- |
| Interface em português e tema vermelho/preto | Compilados; prévia testada |
| Editor de trajes e campos numéricos | Correções cobertas por testes offline |
| Sete atributos do personagem em 100 | Comandos implementados; efeitos e persistência no GTA pendentes de teste |
| Sessões com usuários compatíveis | Opção da base ativada por padrão em instalações novas |
| Sessões convencionais protegidas | Queda por heartbeat continua sendo uma limitação documentada da base |
| Chuva de dinheiro | Experimental; criação remota e crédito na conta não confirmados |
| RP para outros jogadores | Não implementado |

## Sessões

Em instalações novas, **Rede → Simulação de dados → Entrar apenas em sessões compatíveis** começa ativado. Configurações antigas do usuário são preservadas. Se essa preferência já estava desativada, ativá-la é uma escolha manual na interface.

Esse modo prioriza usuários compatíveis no matchmaking. Não é uma correção universal de conexão e não autentica o heartbeat exigido por anfitriões convencionais. A [base oficial documenta a desconexão a cada cinco minutos](https://github.com/YimMenu/YimMenuV2#common-issues).

## O que os testes comprovam

As 73 verificações offline cobrem validação de trajes, estados numéricos e booleanos, listas, seleção de atributos e requisições de dinheiro. Chamadas ao GTA são simuladas. Um contexto ImGui real verifica IDs de controles. A suíte não abre nem injeta a DLL no GTA.

Compilação e testes offline não comprovam permanência em uma sessão, compatibilidade com toda atualização do jogo ou salvamento na conta. Quando FSL está presente, progressão pode ficar no armazenamento local, conforme a documentação da base.

## Proveniência

Base inicial: [YimMenuV2, commit 4dae1c6](https://github.com/YimMenu/YimMenuV2/commit/4dae1c6ba6aade8b5f05ac1534dcff09cb394ee3). Créditos e licença GPL-2.0 preservados. Não foi incorporado código proprietário de menus pagos.
