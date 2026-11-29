# Tap Battle — PSP

## Requisitos

- **PSP-2000, 3000 ou Go** com firmware custom (CFW/LCFW, ex.: 6.61 PRO-C ou ARK-4), ou o emulador
  **PPSSPP**.
- A PSP-1000 **não** é suportada: o jogo precisa dos 64 MB de RAM.

## Instalação

1. Converta os assets (veja o `README.md` da pasta `Final`), por exemplo:
   ```
   Conversor\converter.bat        (pergunta a pasta do APK e o destino)
   ```
2. Copie a pasta `PSP` daqui para a raiz do Memory Stick (junta com a `PSP` que já existe). Fica:
   ```
   ms0:/PSP/GAME/TapBattle/EBOOT.PBP
   ```
3. Copie o **conteúdo** da pasta convertida para `ms0:/PSP/GAME/TapBattle/assets/`:
   ```
   ms0:/PSP/GAME/TapBattle/assets/common.pac
   ms0:/PSP/GAME/TapBattle/assets/gamedata.pac
   ms0:/PSP/GAME/TapBattle/assets/bgm_00.ogg  ...
   ```
4. No XMB: *Jogo → Memory Stick → Tap Battle*.

**PPSSPP:** pelo mesmo caminho dentro da pasta `memstick` do PPSSPP (*Arquivo → Abrir pasta do
Memory Stick*), ou abra o `EBOOT.PBP` direto com a pasta `assets/` ao lado. A fonte do firmware já
vem no PPSSPP.

Save e log ficam em `ms0:/PSP/GAME/TapBattle/data/` (criada sozinha). Para começar do zero, apague
essa pasta.

## Controles

O jogo original é de toque. Os botões do PSP fazem os toques:

| PSP | Menus | Luta |
|---|---|---|
| Analógico | move o cursor | move o cursor |
| X | toque no cursor (segurar = arrastar) | **A** (ataque) |
| O | 1º botão da tela | **B** |
| Quadrado | 2º botão da tela | **X** |
| Triângulo | 3º botão da tela | **Y** |
| R | 5º botão da tela | botão de cima, à direita |
| L | 4º botão da tela | retrato do jogador (IRA) |
| Direcional | stick / deslizar da tela | stick virtual (andar, pular, defender) |
| SELECT | — | toque no cursor (ex.: PAUSA, disputa de golpes) |
| START | voltar (o "voltar" do Android) | voltar |

"N-ésimo botão da tela" segue a ordem em que o jogo cria os botões. Exemplo: na seleção de
personagem, O e Quadrado são as setas e Triângulo confirma. Quando um botão não tem tecla óbvia,
o cursor com X sempre funciona.

## Problemas

- **Tela preta logo no início:** a pasta `assets` está faltando ou no lugar errado. Tem que ser
  `PSP/GAME/TapBattle/assets/` com os `.pac` direto dentro dela.
- **Travou ou fechou:** mande o `data/log.txt`.
