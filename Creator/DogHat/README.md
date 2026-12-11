# DogHat (VulkanFoxC)

Tradutor do WolfStorm na versão em C, espelhando o papel do tradutor
no VulkanFoxRUST (WolfStormTranslate2D + presets DogRock).

Papel: receber a árvore de elementos descrita em WolfStorm e traduzir
para o que o Hamster lê, gerando:

- `FrontEnd_Vulkan.txt` — blocos `[ELEMENT_i]` com as chaves do
  Hamster (`tag=`, `label=`, `x=`, `y=`, `width=`, `height=`...),
  como a tradução antiga já fazia (`WolfStorm/antigos/WolfTranslate.h`);
- o arquivo do backend em `screen/backend/`, com a tabela de eventos
  do BatGalaxy (id do elemento -> ação do onclick).

**Lei do WolfStorm:** os elementos do front-end são todos em vw e vh
(largura/x em vw, altura/y em vh), porque sem isso não há
responsividade. O DogHat garante a lei e reporta as violações no
resultado, sem parar a UI.

Telefone para o Build: `ConexaoDogHat.h`. Quem liga para o DogHat é
o Build; o DogHat não conhece caminho de outra pasta.

Compilar o teste, da raiz do repositório:

    gcc -std=c11 -Wall -Wextra -I WolfStorm -I Creator/DogHat \
        WolfStorm/WolfStormTree2D.c WolfStorm/WolfStormTranslate2D.c \
        Creator/DogHat/DogHat.c Creator/DogHat/teste_doghat.c \
        -o teste_doghat
