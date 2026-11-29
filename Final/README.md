# Tap Battle — port para PSP e PC

Executáveis prontos para jogar. Os arquivos do jogo (assets) **não vêm junto**. Eles saem do APK
(ou do mod) e passam pelo conversor que está aqui.

```
Final/
├── Conversor/   tb-converter.jar + converter.bat (Windows) / converter.sh (Linux/macOS)
│                tb_converter.py: a mesma conversao em Python, para o celular (Termux)
├── PSP/         EBOOT.PBP já na estrutura do Memory Stick  → veja PSP/README.md
└── Pc/
    ├── windows/ TapBattle.exe                               → veja Pc/README.md
    └── linux/   tapbattle
```

## Passo a passo comum

1. **Instale o Java 17 ou mais novo** (só para converter; ex.: <https://adoptium.net>).
   **No celular:** use a versão Python com o Termux (veja "Converter no celular" abaixo).
2. **Pegue a pasta `assets` do jogo:** abra o APK como zip (7-Zip, WinRAR...) e extraia a pasta
   `assets/`. Ela tem os `.pac`, `bgm_XX.ogg`, `se_XX.ogg`, `save.bin`, `mk.bin`, `loading.png`...
   Pastas de pack extraídas pelo Compiler também servem: o conversor compila e empacota.
3. **Converta** para a pasta `assets` do destino:
   - Windows: `Conversor\converter.bat "C:\caminho\do\apk\assets" "Pc\windows\assets"`
   - Linux: `Conversor/converter.sh ~/apk/assets Pc/linux/assets`
   - PSP: converta para uma pasta qualquer e copie para `PSP/GAME/TapBattle/assets` no Memory Stick
     (veja PSP/README.md).

   No fim sai `relatorio_conversao.txt` na pasta de destino. "Erros: 0" é o esperado; avisos de
   tipos mantidos sem conversão são normais.
4. Siga o README da plataforma.

## Converter no celular (Termux)

```sh
pkg install python python-numpy python-pillow ffmpeg
termux-setup-storage
python /sdcard/Download/Conversor/tb_converter.py /sdcard/TapBattle/assets /sdcard/TapBattle/convertido
```

O resultado é o mesmo do conversor Java. Depois copie a pasta `convertido` para o Memory Stick do
PSP (ou para o PC) como `assets`, como no passo 3. O `ffmpeg` e o Pillow são opcionais (veja
`tools/converter_py/README.md`). Pastas de pack extraídas do Compiler só o conversor Java compila;
o Python usa os `.pac`.

## O que funciona

- Logos, abertura, título, menu principal, modo Battle (dificuldade, seleção de personagem, cartas,
  diálogo antes da luta) e a luta (golpes, especiais, combos, disputa de golpes, rounds).
- Textos em japonês com a fonte do firmware do PSP (`jpn0.pgf`); os do mod (UTF-8) também.
- Som: trilhas (OGG) e efeitos/vozes.
- Save em `data/` (criada sozinha).

## Limites conhecidos

- Fora do escopo do port: modos online e Bluetooth, downloads e Extras (vídeos/web).
- Telas que não foram percorridas nos testes podem ter problemas. Se algo travar, mande o
  `data/log.txt`: ele registra cada exceção com a linha do código Java original.
- Use a pasta `assets` **completa** do APK. Com arquivos faltando (por exemplo, só alguns
  `charXX`/`cardXXX`), algumas telas ficam vazias e o modo Battle pode parar numa tela preta ao
  escolher o adversário. O log mostra "arquivo ausente: ..." para cada um.

## Gerar de novo a partir do código

`tools/final/montar_final.sh` recompila tudo (conversor, EBOOT e os dois executáveis de PC) e
atualiza esta pasta. Os requisitos estão no começo do script.
