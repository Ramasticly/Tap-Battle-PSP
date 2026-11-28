#!/bin/sh
# Fase E: converte os assets originais e roda o jogo traduzido no PC e no PPSSPP, com capturas.
#
#   tools/test/run_game.sh <pasta assets do APK> [quadros_pc] [segundos_ppsspp]
#
# Variaveis opcionais:
#   TB_FONT     jpn0.pgf para o PC (padrao: fonte de substituicao do fonte do PPSSPP, se existir)
#   TB_INPUT    entrada roteirizada no PC ("quadro:botoes_hex,...")
#   PRESS       entrada no PPSSPP (--press: "segundos:mascara:duracao,...")
#   PPSSPP      PPSSPPHeadless (sem ele, pula o PPSSPP); NAND = pasta com flash0/
#   SKIP_CONVERT=1 reaproveita build/psp_assets
# Saida em build/run_game/: pc/ (capturas e log), ppsspp/ (capturas e log), resumo.txt
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
SRC=${1:?uso: run_game.sh <pasta assets> [quadros] [segundos]}
FRAMES=${2:-1800}
SECS=${3:-30}
OUT=$ROOT/build/run_game
PA=$ROOT/build/psp_assets
mkdir -p "$OUT/pc" "$OUT/ppsspp"

if [ "$SKIP_CONVERT" != 1 ]; then
  [ -f "$ROOT/tools/converter/target/tb-converter.jar" ] || (cd "$ROOT/tools/converter" && mvn -q -DskipTests package)
  rm -rf "$PA"
  java -jar "$ROOT/tools/converter/target/tb-converter.jar" --in "$SRC" --out "$PA" --report "$OUT/conversao.txt" || true
fi

# PC (ASan + acesso checado)
make -s -C "$ROOT" -f Makefile.host all
FONT=${TB_FONT:-/opt/ppsspp-build/src/assets/flash0/font/jpn0.pgf}
rm -rf "$OUT/pc" && mkdir -p "$OUT/pc"
TB_FONT=$FONT TB_ASSETS=$PA TB_DATA=$OUT/pc TB_FRAMES=$FRAMES TB_SHOT_EVERY=${SHOT_EVERY_FRAMES:-120} \
  "$ROOT/build/host/tapbattle_host" > "$OUT/pc/stdout.txt" 2>&1 || echo "PC terminou com erro (ver pc/stdout.txt)"

# PPSSPP
if [ -n "$PPSSPP" ]; then
  make -s -C "$ROOT" CHECKED=${PSP_CHECKED:-1}
  rm -rf "$OUT/ppsspp" && mkdir -p "$OUT/ppsspp"
  PPSSPP=$PPSSPP NAND=$NAND ASSETS=$PA OUT=$OUT/ppsspp RUN_SECONDS=$SECS SHOT_EVERY=${SHOT_EVERY_SECS:-2} \
    "$ROOT/tools/psp/run_headless.sh" ${PRESS:+--press=$PRESS} > "$OUT/ppsspp/stdout.txt" 2>&1 || echo "PPSSPP terminou com erro"
fi

{
  echo "== conversao"; tail -n 6 "$OUT/conversao.txt" 2>/dev/null
  for side in pc ppsspp; do
    f=$OUT/$side/stdout.txt
    [ -f "$f" ] || continue
    echo "== $side"
    echo "efeitos ausentes: $(grep -c 'efeito ausente' "$f")"
    grep -E "arquivo ausente|asset ausente|Logue|stats|jexc|ERROR|Invalid|crash" "$f" | grep -v 'efeito ausente' | head -40
  done
} > "$OUT/resumo.txt"
cat "$OUT/resumo.txt"
