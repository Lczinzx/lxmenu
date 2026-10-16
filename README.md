# lxmenu

Menu **experimental para GTA V Online Enhanced**, em Windows x64, com interface em português e cores vermelha/preta. Projeto da área [Ferramentas para games de Lucas](https://github.com/Lczinzx#games).

**[Baixar lxmenu.dll](https://github.com/Lczinzx/lxmenu/releases/latest/download/lxmenu.dll)** · [Versões e histórico](https://github.com/Lczinzx/lxmenu/releases) · [Estado das funções](docs/STATUS.md)

## Recursos

- Interface própria, navegação por abas e categorias e tradução em português.
- Central com busca, favoritos, recentes, perfis de opções e backups.
- Editor de trajes: salvar/carregar arquivos, peças, texturas e cabelo opcional.
- Atributos: resistência, força, capacidade pulmonar, direção, pilotagem, tiro e furtividade em 100, juntos ou individualmente.
- Nível específico do personagem local: campo de 1 a 8000, identificação do personagem ativo e método diferido preservado. Há também uma tentativa experimental nesta sessão, com uma gravação de RP ativo e conferência das leituras do jogo, sem troca automática. Efeito real, desbloqueios e persistência ainda precisam de teste no GTA.
- Torque do veículo configurável de 20% a 180%, desativado por padrão, com opção de aplicar somente ao acelerar.
- Jogadores salvos com busca por nome/ID, filtros online/acompanhados e ordenação por estado.
- Funções preservadas da base: veículos, teletransporte, inventário, personagem e scripts.
- Cache de assinaturas validado antes do uso: endereços fora da imagem, páginas ilegíveis ou bytes alterados são rejeitados e pesquisados novamente. Busca Lua em memória não reutiliza nem sobrescreve o cache de inicialização.
- Correções em limites numéricos, listas, IDs de controles e seleção de jogadores.
- Restauração serializada de opções para evitar callbacks fora de ordem.
- Preparo normal opcional ao abrir o Home/Social Club.
- Diagnóstico passivo no log: estados da sessão, perda dos pares, contadores de eventos de conexão, aviso de NAT e relay disponível. Registra revisão do fonte e versões lidas do jogo/Online. Motivos não expostos pela interface do jogo permanecem explicitamente desconhecidos; não constitui correção comprovada de NAT ou das quedas.

## Sessões e limites

O alvo é **Online Enhanced**, não GTA Legacy. A busca exclusiva por usuários compatíveis começa desativada nas instalações novas. Preferências já salvas não são sobrescritas.

Para hospedar amigos, use **Rede → Sessão → Entrar → Criar sessão normal de amigos**. Essa ação desativa a busca exclusiva e a entrada rápida, aguarda a restauração das configurações e solicita uma sessão fechada de amigos pelo fluxo do jogo. Essas duas preferências ficam salvas. Para entrar na sessão hospedada por um amigo, use os campos de nome/ID Rockstar com **Entrada normal em sessão de amigo** marcada.

**Rede → Sessão → Entrar → Preparar entrada pelo Home** começa ativado em instalações novas. Ao abrir o Social Club, aplica o preparo normal uma vez, quando não há transição ativa. Desativa busca exclusiva e entrada rápida e mantém essas preferências salvas. Convites e seleção da sessão continuam pelo GTA.

**Não há garantia de conexão 100% estável.** A base documenta desconexões por heartbeat com anfitriões protegidos pelo BattlEye. Selecionar sessões compatíveis não corrige esse requisito em sessões convencionais. Consulte [STATUS.md](docs/STATUS.md).

Dinheiro para terceiros permanece experimental, sem crédito online confirmado. RP para outros jogadores não está implementado. Compilação e testes offline não comprovam efeitos no GTA ou salvamento na conta.

No teste relatado pelo usuário, a tentativa experimental de aplicar o nível nesta sessão não teve efeito observado. A revisão atual acrescenta um diagnóstico final para distinguir gravação recusada, estado indisponível e gravação aceita sem atualização observada. Não apresenta essa tentativa como corrigida.

## Download e uso

Baixe `lxmenu.dll` e `SHA256SUMS.txt` na última release. Confira o arquivo:

```powershell
Get-FileHash .\lxmenu.dll -Algorithm SHA256
```

O menu abre com `INSERT` ou `Ctrl+\`. Configurações, scripts e logs ficam em `%APPDATA%\lxmenu`. Consulte os requisitos e limites de conexão em [STATUS.md](docs/STATUS.md).

## Compilar e testar

Requisitos: Windows x64, Visual Studio C++ Build Tools, SDK do Windows, LLVM/Clang com C++23, CMake, Ninja e Python 3. Dependências fixadas em `cmake/`.

```powershell
.\tools\build.ps1
.\tools\test.ps1
```

Saída: `build/lxmenu.dll`. Os testes simulam chamadas GTA e não abrem o jogo.

## Atualizações

Alterações de código enviadas para `main` acionam compilação e testes offline no GitHub Actions, sem publicar uma release automaticamente. A publicação exige execução manual do workflow com `publish` habilitado, depois da revisão. Versões anteriores permanecem disponíveis. Falhas de compilação/testes impedem a publicação daquela execução.

O link de download acompanha a release mais recente. [Processo de atualização](docs/UPDATES.md).

## Licença

Distribuído sob a licença **GPL-2.0**, disponível em [LICENSE](LICENSE). Avisos de autoria e dependências permanecem no código e histórico. O código-fonte correspondente a cada DLL fica no commit/tag da release.

## Suporte e apoio

Para relatar um problema ou sugerir uma melhoria, [abra uma issue neste projeto](https://github.com/Lczinzx/lxmenu/issues/new). Informe versão, dispositivo e passos para reproduzir; remova dados pessoais e credenciais dos anexos.

Quer apoiar o desenvolvimento? Consulte a [área oficial de apoio](https://github.com/Lczinzx#apoio). Doações ainda não estão ativadas; o canal de recebimento será informado nessa página. O suporte não depende de doação.
