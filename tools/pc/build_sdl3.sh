#!/bin/sh
# Compila o SDL3 estatico para o executavel de PC (Linux e/ou Windows via MinGW).
#   tools/pc/build_sdl3.sh <fonte do SDL3> [linux|windows|all]
# Saida: build/sdl3-linux e build/sdl3-windows (prefixo de instalacao: include/ e lib/libSDL3.a).
# Linux: precisa dos -dev de X11/ALSA/PulseAudio no momento da compilacao; em tempo de execucao
# o SDL carrega essas bibliotecas dinamicamente (o binario roda mesmo sem alguma delas).
set -e
SRC=${1:?uso: build_sdl3.sh <fonte do SDL3> [linux|windows|all]}
WHAT=${2:-all}
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
COMMON="-G Ninja -DCMAKE_BUILD_TYPE=Release -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF"
if [ "$WHAT" = linux ] || [ "$WHAT" = all ]; then
  cmake -S "$SRC" -B "$ROOT/build/sdl3-linux-obj" $COMMON -DCMAKE_INSTALL_PREFIX="$ROOT/build/sdl3-linux" \
        -DSDL_WAYLAND=OFF -DCMAKE_POSITION_INDEPENDENT_CODE=ON
  cmake --build "$ROOT/build/sdl3-linux-obj"
  cmake --install "$ROOT/build/sdl3-linux-obj"
fi
if [ "$WHAT" = windows ] || [ "$WHAT" = all ]; then
  TC="$ROOT/build/mingw-toolchain.cmake"
  cat > "$TC" <<TCEOF
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)
set(CMAKE_FIND_ROOT_PATH /usr/x86_64-w64-mingw32)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
TCEOF
  cmake -S "$SRC" -B "$ROOT/build/sdl3-windows-obj" $COMMON -DCMAKE_TOOLCHAIN_FILE="$TC" \
        -DCMAKE_INSTALL_PREFIX="$ROOT/build/sdl3-windows"
  cmake --build "$ROOT/build/sdl3-windows-obj"
  cmake --install "$ROOT/build/sdl3-windows-obj"
fi
