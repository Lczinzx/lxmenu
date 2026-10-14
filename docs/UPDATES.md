# Publicação das versões

Repositório: [Lczinzx/lxmenu](https://github.com/Lczinzx/lxmenu).

1. Editar o código, preservando referências e chaves de comandos.
2. Compilar e verificar as alterações, diferenciando testes offline e no GTA.
3. Enviar o commit para `main`. O workflow compila no Windows x64 e testa.
4. Depois da revisão, executar manualmente o workflow em `main` com `publish=true` para publicar release `build-N`, vinculada ao commit da execução, com `lxmenu.dll` e `SHA256SUMS.txt`. O padrão é `publish=false`: apenas compilar e testar.
5. A nova release passa a ser a mais recente. O link `releases/latest/download/lxmenu.dll` continua válido; versões anteriores ficam disponíveis.

Pushes e pull requests são compilados e testados, mas não publicam DLL. Falhas também não publicam.

Atualizações da base exigem integração e revisão antes do envio. O workflow não incorpora código upstream automaticamente nem verifica estabilidade de sessões.

Publicações manuais devem informar commit de origem, checksum, verificações e limites. Compilar não comprova conexão 100% estável.
