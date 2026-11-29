#!/bin/sh
# Converte a pasta de assets do APK (ou do mod) para o formato do port.
#   ./converter.sh <pasta assets do APK> <pasta destino>
# Exemplos:
#   ./converter.sh ~/TapBattle/assets ../Pc/linux/assets
#   ./converter.sh ~/TapBattle/assets /media/PSP/PSP/GAME/TapBattle/assets
set -e
[ $# -eq 2 ] || { echo "uso: $0 <pasta assets do APK> <pasta destino>"; exit 2; }
command -v java >/dev/null 2>&1 || { echo "Java nao encontrado: instale o Java 17 ou mais novo."; exit 1; }
DIR=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$2"
java -jar "$DIR/tb-converter.jar" --in "$1" --out "$2" --report "$2/relatorio_conversao.txt"
echo "Pronto. Relatorio em: $2/relatorio_conversao.txt"
