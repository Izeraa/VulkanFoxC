# BatGalaxy (VulkanFoxC)

Backend do WolfStorm na versão em C, espelhando `Creator/BatGalaxy/` do VulkanFoxRUST.

Papel: cuidar dos elementos da tela, da lógica e das respostas do front-end (clique/eventos), gerando o arquivo em `screen/backend/` com a tabela de eventos para o front-end ler.

## Contrato (igual ao do Rust)

- O elemento carrega a ação como texto: `onclick = "toggle_sidebar"`.
- A tabela gerada liga id do elemento -> nome da ação.
- Símbolos: `batgalaxy_start`, `batgalaxy_action_for`, `batgalaxy_stop`, `batgalaxy_abi_version`.
- Ações internas já prontas: `toggle_sidebar`, `toggle_dropdown`, `layer:<nome>`, `screen:<nome>`, `window:close`. Qualquer outra ação é devolvida para a aplicação decidir.

## Arquivos

- `BatGalaxy.h` / `BatGalaxy.c` — o contrato e a implementação em C11.
- `BatGalaxyGerado_Exemplo.h` — exemplo do arquivo gerado em `screen/backend/` (não editar na mão).
- `teste_batgalaxy.c` — teste mínimo do contrato.

Compilar o teste: `gcc -std=c11 -Wall -Wextra BatGalaxy.c teste_batgalaxy.c -o teste_batgalaxy`

Ver `ReadMe/Problema-Backend-WolfStorm.txt` e `ReadMe/Espelhamento-Rust-C.txt`.
