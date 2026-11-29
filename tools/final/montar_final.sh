#!/bin/sh
# Gera a pasta Final/ (executaveis prontos + conversor) a partir do codigo.
#   tools/final/montar_final.sh [fonte do SDL3]
# Precisa: pspdev (psp-config no PATH), gcc, x86_64-w64-mingw32-gcc, Maven + Java 17, cmake/ninja.
# O SDL3 estatico e compilado uma vez em build/sdl3-* (tools/pc/build_sdl3.sh).
# Os READMEs ficam versionados em Final/ e nao sao tocados aqui.
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
SDL_SRC=${1:-/opt/ppsspp-build/sdl3}
cd "$ROOT"

# 1. conversor
(cd tools/converter && mvn -q -DskipTests package)
mkdir -p Final/Conversor
cp tools/converter/target/tb-converter.jar Final/Conversor/
cp tools/converter_py/tb_converter.py Final/Conversor/      # versao Python (Termux / celular)

# 2. PSP. CHECKED=1: todo acesso a array/objeto do codigo traduzido e checado, como no Java. Os
# try/catch do jogo (o Run inteiro, o Draw) dependem disso: sem checagem, um NullPointerException
# que o Java capturaria (ex.: arquivo de carta ausente) vira travamento. Custa ~1,5 ms por quadro.
make -s CHECKED=1
mkdir -p Final/PSP/PSP/GAME/TapBattle
cp EBOOT.PBP Final/PSP/PSP/GAME/TapBattle/

# 3. PC
for p in linux windows; do
  [ -f "build/sdl3-$p/lib/libSDL3.a" ] || tools/pc/build_sdl3.sh "$SDL_SRC" "$p"
  make -s -f Makefile.pc PLATFORM=$p -j"$(nproc)"
done
mkdir -p Final/Pc/linux Final/Pc/windows
cp build/pc-linux/tapbattle Final/Pc/linux/
cp build/pc-windows/TapBattle.exe Final/Pc/windows/
for p in linux windows; do
  cp build/sdl3-$p/share/licenses/SDL3/LICENSE.txt Final/Pc/$p/LICENSE-SDL3.txt
done
echo "Final/ atualizada:"
find Final -type f | sort
