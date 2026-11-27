# Conversor de assets Tap Battle → PSP

Programa Java (PC) que transforma os assets do jogo, em `.pac` originais **ou pastas de pack extraídas
pelo Compiler**, no formato que o port PSP carrega.

A biblioteca do Compiler está em `lib/global/` (pacote `com.zue.gd.util`), **sem alterações**. Para
atualizar, substitua a pasta pela nova versão do `global/`. A única dependência Android dela
(`android.graphics.BitmapFactory`, usada só para medir `.webp` dos Extras) é coberta por um shim em
`src/main/java/android/graphics/`.

## Build

```sh
cd tools/converter
mvn -q package          # roda os testes e gera target/tb-converter.jar
```

Requer Java 17 ou mais novo e Maven.

## Uso

```sh
# pasta de assets inteira (.pac, pastas de pack, ogg, png soltos, save.bin...)
java -jar target/tb-converter.jar --in "Tap Battle/assets" --out psp_assets --report relatorio.txt

# um pack só
java -jar target/tb-converter.jar --pack "Tap Battle/assets/char05" --out psp_assets
java -jar target/tb-converter.jar --pac char05.pac --out psp_assets
```

| Opção | Efeito |
|---|---|
| `--prefer-pac` | Quando existem a pasta `xx/` e o `xx.pac`, usa o `.pac`. O padrão é a pasta, mesma regra do Compiler no jogo. |
| `--verbose` | Lista cada textura (tamanho, formato, cores) no relatório. |
| `--report` | Grava o relatório num arquivo, além de imprimir na tela. |

Código de saída: `0` = ok, `1` = houve erros (o pack com erro não é gerado), `2` = uso incorreto.

Copie o conteúdo de `--out` para `ms0:/PSP/GAME/TCB/assets/`.

## O que acontece com cada arquivo

| Entrada | Saída |
|---|---|
| `xx.pac` | `xx.pac` PSP: mesmo contêiner, com as imagens trocadas por texturas `ptx` |
| pasta `xx/` | Compilada numa cópia temporária (`PacBuilder.build`), empacotada (`RealPacBuilder.packFolder`) e convertida. Erros de compilação dos `.txt` aparecem no relatório e o pack não é gerado. |
| `se_NN.ogg` | `se_NN.wav` (PCM 16 bits, mesma taxa e canais) |
| `bgm_NN.ogg` e outros `.ogg` | Copiados (tocados em streaming no PSP) |
| `*.png` soltos (ex.: `loading.png`) | `*.ptx`. O runtime procura `.ptx` quando o jogo pede `.png`. |
| `*.bin` soltos (`save.bin`, `mk.bin`) | Copiados |
| `#HELP`, outros arquivos | Ignorados (com aviso) |

Dentro dos `.pac`:

| Entrada | No `.pac` PSP |
|---|---|
| `png` | `ptx` (textura pronta) |
| `spr` | Mesmo mini-`.pac`, com `png` → `ptx` |
| `wav` | **Bytes idênticos.** O jogo toca do byte 44 em diante como 22050 Hz, mono, 16 bits, ignorando o cabeçalho. O relatório avisa quando o cabeçalho diz outra coisa. |
| `act` `bin` `cnv` `dac` | Bytes idênticos |
| `vid` `web` (Extras) e tipos desconhecidos | Removidos, com aviso (fora do escopo) |

## Formato `ptx` (PTX1)

Little-endian, cabeçalho de 32 bytes:

| Offset | Tamanho | Campo |
|---|---|---|
| 0 | 4 | `"PTX1"` |
| 4 | 2+2 | `w`, `h`: tamanho original (o jogo calcula UV com ele) |
| 8 | 2+2 | `sw`, `sh`: tamanho armazenado (≤ 512; menor que o original se a imagem foi reduzida) |
| 12 | 2+2 | `pw`, `ph`: buffer em potência de 2 |
| 16 | 1 | formato: `0` = ABGR8888, `1` = CLUT8, `2` = CLUT4 |
| 17 | 1 | swizzle (`1` = blocos de 16 bytes × 8 linhas, layout rápido do GU) |
| 20 | 4 | tamanho dos pixels |
| 24 | 4 | offset da paleta (ABGR8888, alinhada em 16) |
| 28 | 4 | número de cores da paleta (256, 16 ou 0) |
| 32 | … | pixels; depois a paleta |

- A paleta só é usada quando a imagem tem ≤ 16 ou ≤ 256 cores RGBA **exatas**, ou seja, sem perda.
  Fora isso, 8888.
- Imagens acima de 512 px são reduzidas por média de caixa (o PSP não aceita textura maior). Como o UV
  do jogo é relativo ao tamanho original, nada muda no código do jogo.
- O PNG é decodificado por `PngDecoder` (não pelo ImageIO), com o mesmo resultado do stb_image do runtime:
  sem correção de gamma ou de perfil de cor.
