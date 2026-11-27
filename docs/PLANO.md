# Plano do port — Tap Battle para PSP

## Base

O código-fonte de referência está em `original/java/`: 32 arquivos (~38 mil linhas) do projeto Sketchware.

- `TCBManajer.java` (32,5 mil linhas, 245 métodos) concentra toda a lógica do jogo. É um laço único:
  `AndroidGLRender.onDrawFrame` chama `TCBManajer.Run(gw)` uma vez por quadro, a ~60 fps.
- Os gráficos usam GL ES 1.0 de função fixa e passam todos por `Graphics2D`. Isso mapeia direto no sceGu.
- As imagens são PNG dentro dos `.pac`. O caminho criptografado (`a.l` / `libabc.so`) está desligado
  (`GlobalH.isPriv = false`) e não é portado.

## Decisões

| Tema | Decisão |
|---|---|
| Linguagem | C (gnu99), compilado com `-fwrapv -fno-strict-aliasing`, para manter a aritmética do Java. |
| Resolução | Altura lógica 320 reduzida para 272 (escala 0,85); largura lógica 564; área de jogo 480×320 centralizada. Feito pela matriz de projeção, igual ao Android. |
| Controles (provisório) | Botões e analógico do PSP alimentam o gamepad virtual do `Controller` (`AddPad`); cursor no analógico só nos menus. |
| Escopo v1 | Apenas os modos originais offline. Bluetooth, lobby online, compras e SMAP viram stubs. |
| Assets | Um **conversor** offline transforma os `.pac` originais em `.pac` PSP (texturas prontas, áudio convertido). Até ele existir, o runtime decodifica PNG com stb_image. |
| Arrays Java | Ponteiros C com o comprimento num cabeçalho (`jrt.h`, `JLEN`). Sem GC: quem aloca libera. |
| Erros de tradução | Nada de "TODO silencioso": o que não tiver equivalente deve **falhar na compilação**. |

## Estrutura

```
src/platform/   plat (arquivos, tempo, log), gfx (sceGu | software), input
src/game/       ports das classes Java (graphics2d, gamedata, keydata, ...)
src/main.c      boot; por enquanto um visualizador de .pac
original/java/  fonte Java de referência (somente leitura)
tools/          conversor de assets, tradutor do TCBManajer, testes
```

O build PC (`make -f Makefile.host`) usa um rasterizador por software com o mesmo comportamento do
backend sceGu. Ele grava capturas de tela (`TB_SHOT`) e aceita entrada roteirizada (`TB_INPUT`), então
dá para testar sem emulador. Ele é compilado com ASan/UBSan.

## Etapas

1. [x] Plataforma: arquivos, tempo, log, gfx (sceGu + software), entrada bruta.
2. [x] `Graphics2D`, `GameData`/`SpriteData` (leitura de `.pac`), `KeyData`, `GameTimer`, `TCB`, `ObjReq`,
       `GlobalWork`, `InitScreen`.
3. [ ] `Controller` + mapeamento dos botões do PSP; `Utility`; `PrivGameData` (save); `StringTexture`
       (texto em tempo de execução: intraFont ou stb_truetype).
4. [ ] `SoundEffect`: WAV dos personagens (PCM) e OGG de trilhas e efeitos.
5. [ ] Tradutor do `TCBManajer` (`tools/tcbm2c`), específico para os padrões deste código, com revisão
       manual de cada `GameN`.
6. [ ] Conversor de assets (aguardando a biblioteca de assets para análise do formato).
7. [ ] Testes no PPSSPP e em hardware real; desempenho e memória (~24 MB úteis no PSP-1000).

## Formato `.pac` original (little-endian)

```
u16 count
count × { s32 offset; s32 size; char type[4]; u32 reservado }   // 16 bytes por entrada
dados (o offset é relativo ao fim da tabela: 2 + count*16)
```

Tipos: `png`, `act`, `bin`, `cnv`, `dac`, `spr` (contém outro `.pac` com `png` + `bin`), `wav`.
