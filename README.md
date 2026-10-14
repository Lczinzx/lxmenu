# lxmenu

Menu **experimental para GTA V Online Enhanced**, em Windows x64, com interface em português e cores vermelha/preta. Projeto da área [Ferramentas para games de Lucas](https://github.com/Lczinzx#games).

**[Baixar lxmenu.dll](https://github.com/Lczinzx/lxmenu/releases/latest/download/lxmenu.dll)** · [Versões e histórico](https://github.com/Lczinzx/lxmenu/releases) · [Estado das funções](docs/STATUS.md)

## Recursos

- Interface própria, navegação por abas e categorias e tradução em português.
- Editor de trajes: salvar/carregar arquivos, peças, texturas e cabelo opcional.
- Atributos: resistência, força, capacidade pulmonar, direção, pilotagem, tiro e furtividade em 100, juntos ou individualmente.
- Funções preservadas da base: veículos, teletransporte, inventário, personagem e scripts.
- Correções em cache, limites numéricos, listas, IDs de controles e seleção de jogadores.

## Sessões e limites

O alvo é **Online Enhanced**, não GTA Legacy. A busca por sessões com usuários compatíveis é o padrão das instalações novas. Preferências já salvas não são sobrescritas.

**Não há garantia de conexão 100% estável.** A base documenta desconexões por heartbeat com anfitriões protegidos pelo BattlEye. Selecionar sessões compatíveis não corrige esse requisito em sessões convencionais. Consulte [STATUS.md](docs/STATUS.md).

Dinheiro para terceiros permanece experimental, sem crédito online confirmado. RP para outros jogadores não está implementado. Compilação e testes offline não comprovam efeitos no GTA ou salvamento na conta.

## Download e uso

Baixe `lxmenu.dll` e `SHA256SUMS.txt` na última release. Confira o arquivo:

```powershell
Get-FileHash .\lxmenu.dll -Algorithm SHA256
```

O menu abre com `INSERT` ou `Ctrl+\`. Configurações, scripts e logs ficam em `%APPDATA%\lxmenu`. Os requisitos de carregamento e limites de conexão seguem a [documentação da base](https://github.com/YimMenu/YimMenuV2#how-to-use).

## Compilar e testar

Requisitos: Windows x64, Visual Studio C++ Build Tools, SDK do Windows, LLVM/Clang com C++23, CMake, Ninja e Python 3. Dependências fixadas em `cmake/`.

```powershell
.\tools\build.ps1
.\tools\test.ps1
```

Saída: `build/lxmenu.dll`. Os testes simulam chamadas GTA e não abrem o jogo.

## Atualizações

Alterações de código enviadas para `main` acionam o GitHub Actions: compilar, testar offline e publicar nova release com DLL e SHA-256. Versões anteriores permanecem disponíveis. Falhas de compilação/testes impedem a publicação daquela execução.

O link de download acompanha a release mais recente. [Processo de atualização](docs/UPDATES.md).

## Créditos e licença

Derivado de [YimMenu/YimMenuV2](https://github.com/YimMenu/YimMenuV2), inicialmente no commit `4dae1c6ba6aade8b5f05ac1534dcff09cb394ee3`. Versão independente, sem afiliação oficial com os autores da base ou Rockstar Games.

Licença **GPL-2.0** preservada em [LICENSE](LICENSE). Créditos e dependências originais permanecem no código e histórico. O código-fonte correspondente a cada DLL fica no commit/tag da release.
