# Publicação das versões

Repositório: [Lczinzx/lxmenu](https://github.com/Lczinzx/lxmenu).

1. Editar o código, preservando referências e chaves de comandos.
2. Compilar e verificar as alterações, diferenciando testes offline e no GTA.
3. Enviar o commit para `main`. O workflow compila no Windows x64 e testa.
4. Com os testes aprovados, publicar release `build-N`, vinculada ao commit da execução, com `lxmenu.dll` e `SHA256SUMS.txt`.
5. A nova release passa a ser a mais recente. O link `releases/latest/download/lxmenu.dll` continua válido; versões anteriores ficam disponíveis.

Pull requests são compiladas e testadas, mas não publicam DLL. Falhas também não publicam.

Atualizações do YimMenuV2 exigem integração e revisão antes do envio. O workflow não incorpora código upstream automaticamente nem verifica estabilidade de sessões.

Publicações manuais devem informar commit de origem, checksum, verificações e limites. Compilar não comprova conexão 100% estável.
