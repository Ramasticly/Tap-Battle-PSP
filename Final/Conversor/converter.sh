#!/bin/sh
# Converte a pasta de assets do APK (ou do mod) para o formato do port (conversor Java).
#   ./converter.sh                          (pergunta as pastas)
#   ./converter.sh <pasta assets do APK> <pasta destino>
set -e
command -v java >/dev/null 2>&1 || { echo "Java nao encontrado: instale o Java 17 ou mais novo."; exit 1; }
DIR=$(cd "$(dirname "$0")" && pwd)
if [ $# -ge 2 ]; then
  IN=$1; OUT=$2
else
  echo "== Conversor Tap Battle (assets do APK -> PSP/PC) =="
  while :; do
    printf "Pasta com os assets originais (do APK): "; read -r IN
    IN=$(printf '%s' "$IN" | sed "s/^[ \"']*//; s/[ \"']*\$//")
    [ -d "$IN" ] && break
    echo "  pasta nao encontrada: $IN"
  done
  DEF="${IN%/}_convertido"
  case "$(basename "$IN")/$(basename "$(dirname "$IN")")" in assets/assets) DEF=$(dirname "$IN");; esac
  printf "Pasta de destino [%s]: " "$DEF"; read -r OUT
  OUT=$(printf '%s' "$OUT" | sed "s/^[ \"']*//; s/[ \"']*\$//")
  [ -n "$OUT" ] || OUT=$DEF
fi
mkdir -p "$OUT"
java -jar "$DIR/tb-converter.jar" --in "$IN" --out "$OUT" --report "$OUT/relatorio_conversao.txt"
echo "Pronto. Relatorio em: $OUT/relatorio_conversao.txt"
