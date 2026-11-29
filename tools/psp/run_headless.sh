#!/bin/sh
# Roda o EBOOT no PPSSPP headless (sem janela) e grava capturas de tela.
#   PPSSPP=/caminho/PPSSPPHeadless ASSETS=<saida do conversor> tools/psp/run_headless.sh [opcoes extras]
# Variaveis:
#   PPSSPP   binario PPSSPPHeadless (obrigatorio)
#   NAND     pasta que contem flash0/ (fontes do firmware; no fonte do PPSSPP: assets/)
#   ASSETS   pasta com os .pac convertidos (copiada para assets/ do jogo)
#   OUT      pasta de saida (padrao build/ppsspp); recebe o cartao de memoria, capturas e log.txt
#   SHOTS    lista "segundos:arquivo,..." para --screenshot-at (padrao 2:shot.png)
#   RUN_SECONDS tempo emulado (padrao 4)
#   SHOT_EVERY  captura a cada N segundos emulados (alternativa a SHOTS; arquivos shot_<s>.png em OUT)
#   INPUT    roteiro "quadro:botoes[@x,y],..." gravado em testinput.txt (src/platform/input_script.h)
# Opcoes extras vao direto para o PPSSPP (ex.: --press=2.5:0x4000:0.2 aperta X).
set -e
: "${PPSSPP:?defina PPSSPP=/caminho/PPSSPPHeadless}"
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUT=${OUT:-$ROOT/build/ppsspp}
MS=$OUT/memstick
GAME=$MS/PSP/GAME/TCB
SECONDS_RUN=${RUN_SECONDS:-4}
rm -rf "$GAME/data"
mkdir -p "$GAME/assets"
cp "$ROOT/EBOOT.PBP" "$GAME/"
[ -n "$ASSETS" ] && cp -r "$ASSETS"/. "$GAME/assets/"
rm -f "$GAME/testinput.txt"
[ -n "$INPUT" ] && printf '%s\n' "$INPUT" > "$GAME/testinput.txt"
if [ -z "$SHOTS" ] && [ -n "$SHOT_EVERY" ]; then
  t=$SHOT_EVERY
  while [ "$(echo "$t <= $SECONDS_RUN" | bc)" = 1 ]; do
    SHOTS="${SHOTS:+$SHOTS,}$t:$OUT/shot_$t.png"
    t=$(echo "$t + $SHOT_EVERY" | bc)
  done
fi
SHOTS=${SHOTS:-2:$OUT/shot.png}
set -- --memstick="$MS" --timeout-emulated="$SECONDS_RUN" --screenshot-at="$SHOTS" "$@"
[ -n "$NAND" ] && set -- --nand="$NAND" "$@"
"$PPSSPP" "$@" "$GAME/EBOOT.PBP"
echo "--- log.txt ---"
cat "$GAME/data/log.txt" 2>/dev/null || echo "(sem log)"
