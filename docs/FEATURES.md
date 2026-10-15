# Funções e limites do lxmenu

Este mapa descreve a implementação disponível. Não representa equivalência integral com menus comerciais nem certificação dentro do GTA. Uma prévia interativa demonstra a interface e simula ações.

| Área | Implementação | Limites atuais |
| --- | --- | --- |
| Navegação | Busca global, favoritos, recentes, categorias e estilo compacto opcional | Campos internos de editores dinâmicos não são comandos individuais de perfil |
| Configurações | Perfis, validação de estados, backup e restauração, gravação atômica | Falha de disco pode impedir persistência |
| Personagem | Sete atributos em 100, cura/colete configuráveis, editor de trajes e desfazer, animações/cenários | Efeito e salvamento online exige teste no jogo |
| Visão | Noturna/térmica exclusivas, HUD/radar, mira visual | Prévia não executa os efeitos GTA |
| Nível local | Campo 1–8000, tabela/fórmula de RP, leitura do personagem e pedido único com identidade capturada | Redução, nível 1/zero RP, processamento Enhanced e persistência não confirmados |
| Armas | Oficina de componentes, munição, pinturas, cores MkII e arsenais locais | Catálogo conhecido, sem garantia para armas futuras; MagicBullet não implementado |
| Veículos | Criação, editor, salvos, portas/vidros, assentos, motor, luzes, travas, sujeira, capota e torque por quadro | Handling completo, limites de velocidade com restauração e prévia 3D pendentes |
| Teletransporte | Coordenadas e histórico local de 20 posições com validação de alvo | Não transfere essa segurança automaticamente a rotinas legadas |
| Mapas XML | Objetos locais Menyoo, até 2 MiB/250 objetos, texturas 1–15, validação e rollback rastreado | Veículos, personagens e anexos recusados; remover objetos antes de descarregar a DLL |
| Scripts | Editor Lua, checagem de sintaxe, salvar/carregar; revisão de limites e recarga de bytecode | Scripts externos e descarregamento global exigem revisão própria |
| Jogadores | Snapshots e identidades; jogadores salvos com busca/filtros, gerações, presença e backup | Consumidores antigos Player/ESP/Lua ainda não estão todos cobertos |
| Sessões | Pedidos de entrada coordenados, cancelamento, preparo pelo Home, limites de leitores e validação de eventos | NAT e permanência em públicas/amigos sem solução comprovada; heartbeat continua uma limitação da base |
| Cassino e desbloqueios | Controles existentes de caça-níqueis, editor de stats e opções pontuais | Não equivale a automação completa de roleta/blackjack, crew-rank ou todos os desbloqueios |
| Dinheiro/RP remoto | Dinheiro experimental; RP remoto ausente | Crédito remoto e persistência não confirmados |

Os materiais públicos de referência não fornecem uma especificação completa e verificável de cada função ou dos mecanismos privados anunciados. O projeto mantém as pendências explícitas e não apresenta botões simulados como funções prontas da DLL.
