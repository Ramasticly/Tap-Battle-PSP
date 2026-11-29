# Tap Battle — PC (Windows e Linux)

Versão de PC do mesmo port: o mesmo código do PSP, com janela, teclado, controle, mouse e som via
SDL3 (já embutido no executável, sem DLL extra).

- **Windows 10/11 64 bits:** `windows/TapBattle.exe`
- **Linux x86-64:** `linux/tapbattle` (X11 ou XWayland; som por PulseAudio/PipeWire/ALSA)

## Montar a pasta do jogo

Ao lado do executável devem ficar:

```
TapBattle.exe        (ou tapbattle no Linux)
assets/              assets convertidos (passo 1)
font/jpn0.pgf        fonte japonesa do firmware do PSP (passo 2)
data/                save e log (criada sozinha)
```

1. **Assets:** converta direto para a pasta `assets` ao lado do executável.
   - Windows: dois cliques em `..\Conversor\converter.bat`. Ele pergunta a pasta do APK e o
     destino; responda `...\windows\assets`.
   - Linux: `../Conversor/converter.sh` (pergunta as pastas) ou
     `../Conversor/converter.sh ~/apk/assets linux/assets`.
2. **Fonte:** copie `jpn0.pgf` para `font/`. Tem duas fontes possíveis:
   - de uma PSP: `flash0:/font/jpn0.pgf`;
   - do PPSSPP: `assets/flash0/font/jpn0.pgf` na pasta de instalação do PPSSPP.

   Sem a fonte o jogo roda, mas os textos em japonês não aparecem.
3. Execute:
   - Windows: duplo clique em `TapBattle.exe`. Na primeira vez o SmartScreen pode avisar
     ("Mais informações → Executar assim mesmo"): o executável não tem assinatura digital.
   - Linux: `chmod +x tapbattle` (se preciso) e `./tapbattle`.

## Controles

**Mouse:** move o cursor do jogo; o clique esquerdo é um toque. Funciona em qualquer tela, inclusive
na luta (PAUSA, disputa de golpes).

| Teclado | Controle (Xbox/PlayStation) | Equivale no PSP | Na luta |
|---|---|---|---|
| Setas | Direcional | Direcional | stick virtual |
| Z | A / Cruz | X | A (ataque) |
| X | B / Círculo | O | B |
| A | X / Quadrado | Quadrado | X |
| S | Y / Triângulo | Triângulo | Y |
| Q / W | LB / RB | L / R | retrato (IRA) / botão de cima |
| Enter ou Esc | Start | START (voltar) | |
| Backspace | Back/Select | SELECT | toque no cursor |
| — | Analógico esquerdo | Analógico (cursor) | |

**F11** ou **Alt+Enter**: tela cheia. A janela pode ser redimensionada à vontade; a imagem mantém
a proporção do PSP (480x272) com faixas pretas. Minimizar pausa o jogo, como no celular.

A tabela completa (menus e luta) está no `README.md` da pasta `PSP`: o mapeamento é o mesmo.

## Opções (avançado)

Variáveis de ambiente: `TB_ASSETS` (outra pasta de assets), `TB_DATA` (outra pasta de save),
`TB_FONT` (outro caminho da fonte). No Linux, `SDL_RENDER_DRIVER=software` força o renderizador por
software, se o driver de vídeo der problema.

## Problemas

- **Janela preta:** confira se a pasta `assets` está ao lado do executável e tem os `.pac`.
- **Travou ou fechou:** mande o `data/log.txt`.

Licença do SDL3 (zlib) em `LICENSE-SDL3.txt`.
