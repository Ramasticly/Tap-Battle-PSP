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
| Hardware alvo | PSP-2000/3000/Go e PPSSPP (52 MB, `PSP_LARGE_MEMORY = 1`). O PSP-1000 (24 MB) não é suportado: o port do colega já passava de 37 MB só até a tela de título. |
| Texto | Fonte japonesa do firmware (`flash0:/font/jpn0.pgf`) com a intraFont, que já vem no SDK do pspdev. |
| Escopo v1 | Apenas os modos originais offline. Bluetooth, lobby online, compras e SMAP viram stubs. |
| Assets | Um **conversor** offline (`tools/converter`, Java) transforma `.pac` e pastas de pack extraídas em `.pac` PSP, com o mesmo contêiner e as imagens trocadas por texturas `ptx`. Ele reaproveita a biblioteca do Compiler sem alterações. O runtime ainda aceita PNG (stb_image), para testes. |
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
3. [x] `Controller` (port fiel), entrada do PSP por toques sintéticos (`psp_input.c`, mapeamento
       provisório), `Utility` (arquivos, `save.bin`, `.pac` crus), `PrivGameData`, `StringTexture` com a
       fonte PGF do firmware (leitor próprio, `pgf.c`).
4. [x] `SoundEffect` sobre um mixer próprio (efeitos, 3 vozes, trilha OGG em streaming).
4b. [x] Casca do jogo (`app.c`: onCreate/onDrawFrame/onPause/onResume), interface do TCBManajer
       (`tcbm_iface.h`) com um provisório de teste (`tcbm_stub.c`), stubs offline (Bluetooth,
       Downloader, smapInit, glview, NewsData, Logue), `AndroidGLTexture` e `offscreen` (sem FBO).
5. [~] Tradutor do `TCBManajer` (`tools/tcbm2c`): fases A–D concluídas (tradução completa, compila
       sem avisos no PC e no PSP, revisão estática). Faltam as fases E (rodar com os assets reais) e
       F (desempenho).
6. [x] Conversor de assets: `tools/converter` (ver o README de lá). Formato `.pac` PSP + `ptx`.
7. [ ] Testes no PPSSPP e em hardware real; desempenho e memória (~24 MB úteis no PSP-1000).

## Formato `.pac` original (little-endian)

```
u16 count
count × { s32 offset; s32 size; char type[4]; u32 reservado }   // 16 bytes por entrada
dados (o offset é relativo ao fim da tabela: 2 + count*16)
```

Tipos: `png`, `act`, `bin`, `cnv`, `dac`, `spr` (contém outro `.pac` com `png` + `bin`), `wav`.
No jogo modificado também existem `vid` e `web` (Extras), que ficam fora do escopo do port.

O `TCBManajer` também lê `.pac` crus (`GetResData2`, `readDataRaw` + `Utility.getPackPos`). Por isso o
`.pac` PSP mantém exatamente o mesmo contêiner: só o conteúdo das entradas `png` muda, para `ptx`.

## Áudio

- **Vozes** (`wav` dentro dos `.pac` de personagem): o original toca os bytes a partir do offset 44 como
  PCM 16 bits, mono, 22050 Hz, ignorando o cabeçalho (`SoundEffect.loadAudioTrack`). O conversor não muda
  esses arquivos.
- **Efeitos** (`se_NN.ogg`, `SoundPool`): o conversor decodifica para WAV PCM16.
- **Trilhas** (`bgm_NN.ogg`, `MediaPlayer`): continuam em OGG, tocadas em streaming com stb_vorbis.

## Texturas: alfa premultiplicado

No Android, `BitmapFactory` gera Bitmap **premultiplicado** e `GLUtils.texImage2D` envia assim para o GL.
O jogo depende disso: o `drawMode 3` usa `GL_ONE, GL_ONE_MINUS_SRC_ALPHA`; com alfa "reto", pixels
transparentes que têm RGB diferente de zero ficam claros. O conversor (`TextureEncoder.premultiply`) e o
caminho PNG do runtime (`texture.c:premultiply_rgba`) premultiplicam com a fórmula do Skia
(`SkMulDiv255Round`). O `StringTexture` também vai precisar gerar a textura premultiplicada.

## Textos (Shift_JIS)

Os textos vêm de `new String(bytes, "Shift_JIS")`. O `gub()` dá `utf-8` só para o idioma 2.
`JStr_fromBytes` (`src/game/jstring.c`) converte para UTF-8 com uma tabela gerada a partir do charset do
próprio Java (`tools/sjis/GenSjisTable.java`, que também gera `tests/sjis_vectors.h`). O resultado é o
mesmo do jogo original, inclusive para bytes inválidos. O `Shift_JIS` do Java é só JIS X 0208 (39 bytes
líderes, sem as extensões NEC/IBM do `windows-31j`).

Para regenerar: `java tools/sjis/GenSjisTable.java src/game/sjis_table.c tests/sjis_vectors.h`.

## Notas para as próximas etapas (lições do port do colega)

- **Tradutor do TCBManajer:** literais `char` não-ASCII (ex. `'\ua000'`) precisam virar número; o
  unário dentro de parênteses (`(short)(-y)`, `(i++)`) precisa ser preservado.
- **Fluxo offline:** o caso 60 vai para o 61 ("baixar dados iniciais") quando `ConfigData[12533] == 0`.
  O `save.bin` enviado já tem 1 nesse byte (vai direto para o 82). Mesmo assim, no port, o 61 deve ser
  tratado como concluído (marcar 1, salvar e seguir), como o caso 99 faz depois do download.
- **StringTexture:** textura de 512×512 premultiplicada. No PSP, desenhar com intraFont dentro de uma
  textura em VRAM (render-to-texture do GU). No PC, fonte bitmap só para testes.
- **Áudio:** o SDK do pspdev tem `libvorbisidec` (Tremor, aritmética inteira), mais rápida que o
  stb_vorbis no PSP, para as trilhas `bgm_NN.ogg`.
- **Depuração no PPSSPP:** `emushot.txt` na pasta do jogo com um número de quadro → o PPSSPP grava
  uma captura nesse quadro (`plat_debug_screenshot`, devctl `kemulator:` 0x20).

## Entrada (toques sintéticos)

O jogo só entende toques (`KeyData`) e um gamepad virtual desenhado na tela (`Controller.AddPad`).
Em vez de mudar a lógica, `psp_input.c` gera toques sintéticos:

| PSP | Toque gerado |
|---|---|
| Analógico | Move o cursor (desenhado por cima do jogo) |
| X | Toque no cursor (segurar = arrastar) |
| O, Quadrado, Triângulo, L, R | Centro dos botões virtuais tipo 4/5/6/7, na ordem do `AddPad` |
| Direcional | Stick virtual (tipo 1/2); se não houver, gesto de deslizar de 80 px na área tipo 3 |
| START | Tecla "voltar" do Android (`gw.bBackKey`) |

O mapeamento é provisório e deve ser ajustado jogando.

## Texto (StringTexture)

`pgf.c` lê a fonte PGF do firmware (`flash0:/font/jpn0.pgf`) e decodifica os glifos na CPU.
`stringtexture.c` os compõe num buffer RGBA premultiplicado de 512×512, enviado como textura no
`flash()`. As métricas da linha (`top`/`bottom`) imitam a Roboto, a fonte padrão do Android, para o
layout bater com o original. No PC, `TB_FONT=<jpn0.pgf>`: o código-fonte do PPSSPP traz uma fonte de
substituição em `assets/flash0/font/`.

## Testes no PPSSPP (headless)

`tools/psp/run_headless.sh` roda o EBOOT no `PPSSPPHeadless` (compilado do código-fonte do PPSSPP com
`-DHEADLESS=ON`), grava capturas (`SHOTS=segundos:arquivo,...`) e mostra o `log.txt`. Botões podem ser
apertados com `--press=SEGUNDOS:MASCARA:DURACAO` (ex.: `0x4000` = X). `NAND` aponta para a pasta que
contém `flash0/` (fontes do firmware).

## Áudio (mixer)

`src/platform/audio_mix.c` mistura tudo em 44.100 Hz estéreo s16:
- 16 canais de efeito, com reamostragem linear de qualquer taxa;
- 3 slots fixos de voz (os 3 AudioTrack do original);
- a trilha OGG, decodificada em streaming com stb_vorbis e com loop sem lacuna.

No PSP, uma thread (prioridade 0x12) envia blocos de 1.024 quadros com `sceAudioOutputPannedBlocking`.
No PC, o mixer é puxado pelos testes (`tests/test_audio.c`), e `audio_host_dump` grava um WAV.

`soundeffect.c` mantém a semântica do Java:
- `stopSE` não corta o som;
- a 4ª voz simultânea é ignorada;
- `load` aceita `.wav` (do conversor) ou `.ogg`.

Única diferença: `releaseAudio` para as vozes antes de liberar os dados. No Java, o GC as deixava
terminar.

## Casca do jogo

- `app.c` reproduz `AndroidGLRender.onDrawFrame`: se `!bThreadActive`, faz `Dispose` e sai; com
  `bAppPause`/`iPauseWait`, espera 3 quadros; senão chama `Run` (respeitando `bRenderStop` e
  `Logue.deuerro`).
- A suspensão do PSP (callback de energia) vira `onPause`/`onResume`. No PC, use
  `TB_PAUSE=quadro:quadro`.
- O TCBManajer é acessado só por `tcbm_iface.h`. Até a tradução, `tcbm_stub.c` mostra uma cena de
  teste, com o layout de botões da batalha, textos, efeitos, voz e trilha. Com `assets/viewer.txt`,
  vira o visualizador de `.pac`.

## TCBManajer traduzido (`tools/tcbm2c`)

- **Por que não o tradutor do colega:** o `TCBManajer.java` dele é outro mod. Só 159 dos nossos 253
  métodos são idênticos, e são os pequenos (12% do código). O tradutor dele deixa construções
  desconhecidas como `J2C_TODO`, que lê 0 sem avisar (274 restantes), e descarta os `try/catch`
  (244 descartados).
- **Como funciona o nosso:** lê `original/java/TCBManajer.java` com o `javalang` (com uma correção
  própria para operadores dentro de parênteses) e gera `src/game/tcbm/tcbm_gen.c`/`.h`. Construção
  desconhecida = erro com a linha do Java, e o código não é gravado. Correções vão no tradutor, em
  `api_map.py` ou em `overrides/`, nunca no C gerado.
  Regenerar: `python3 tools/tcbm2c/tcbm2c.py [--report r.txt]`.
  Testes: `python3 tools/tcbm2c/test_tcbm2c.py`.
- **Semântica do Java:**
  - divisão e resto (`JDIV`/`JMOD`, só com divisor variável);
  - deslocamentos `& 31`;
  - float→int saturado;
  - literais int acima de `0x7FFFFFFF`;
  - `try/catch` com `setjmp`/`longjmp`. Dentro do `try`, os acessos são checados. Nos métodos com
    `try`, locais e parâmetros são `volatile`.
- **Depuração:** cada comando gerado tem `/* J<linha> */`. `CHECKED=1` checa todo acesso a array e a
  objeto (padrão no PC). A exceção sai no log com a linha do `tcbm_gen.c`, por exemplo
  `NullPointerException em tcbm_gen.c:48861` → `/* J29999 */`.
- **`AutoCardTask`:** a thread vira chamada síncrona de `run()`. O jogo só consulta `isEnd()` depois.
- **Revisão estática (fase D):**
  - 1 `Thread.sleep` (15 ms, uma vez, no `Init`);
  - nenhuma espera por outra thread;
  - 303 alocações, das quais 249 no inicializador estático e no construtor; o resto em
    carregamentos e no parse online;
  - 41 concatenações, em nomes de arquivo, parse online e textos;
  - `SetLoad` faz `Dispose` antes de reaproveitar o `GameData`.
  - Strings não são liberadas (sem GC): `GetString`/`SetString` deixam alguns bytes por texto. Medir
    com os assets.
- **Por que o port do colega rodava a 2 fps:** o provável não é a lógica, e sim a camada gráfica que
  emulava GL (vértices na CPU, cópia por draw, conversão de textura) e a falta de liberação de memória.

## Fase E: rodar com os assets reais

- **Boot offline (patch):** o caso 60 do `Game9` iria para a consulta online (82…), e sem rede o
  original cai no 77 ("erro de rede"), que fecha o jogo com um toque. O patch em
  `tools/tcbm2c/patches.py` marca `ConfigData[12533] = 1`, salva e vai direto ao título (693).
  Patches substituem um `case` específico e o tradutor falha se a chave não casar exatamente uma vez.
- **Roteiro:** `tools/test/run_game.sh <assets do APK> [quadros] [segundos]`.
  1. converte para `build/psp_assets`;
  2. roda no PC (ASan + acesso checado) com capturas a cada 120 quadros;
  3. com `PPSSPP=…`, roda o EBOOT (`CHECKED=1`) com capturas a cada 2 s;
  4. escreve `build/run_game/resumo.txt` (arquivos ausentes, exceções com a linha, estatísticas).
- **Estatísticas:** a cada 300 quadros, `log.txt` ganha
  `stats: Run: media/pico | quadro: media/pico | memoria livre | md` (`md` = tela atual do TCBManajer).
- **Recompilação:** trocar `CHECKED`/`TCBM` no `make` do PSP recompila tudo
  (marcador `.flags_psp_*`).

## Save

O `save.bin` (12.906 bytes) é o `TCBManajer.ConfigData` cru. O padrão fica em `assets/` e é copiado para
`data/` na primeira leitura (`Utility_readDataFile`, igual ao Android).
