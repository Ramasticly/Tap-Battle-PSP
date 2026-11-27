# Build PSP (PSPSDK). Uso: make            -> EBOOT.PBP
# Build PC  (testes):     make -f Makefile.host
TARGET = tapbattle

SRC_COMMON = src/main.c \
	src/platform/plat_common.c src/platform/gfx_common.c \
	src/game/graphics2d.c src/game/keydata.c src/game/gametimer.c src/game/structs.c \
	src/game/gamedata.c src/game/texture.c src/game/glrender.c src/game/utility.c src/game/jstring.c src/game/sjis_table.c src/game/controller.c src/game/psp_input.c src/game/pgf.c src/game/stringtexture.c
SRC_PSP = src/platform/plat_psp.c src/platform/gfx_gu.c src/platform/input_psp.c

OBJS = $(SRC_COMMON:.c=.o) $(SRC_PSP:.c=.o)

INCDIR = src third_party
# -fwrapv: overflow de int definido (igual ao Java). -fno-strict-aliasing: leitura de buffers.
CFLAGS = -O2 -G0 -Wall -Wextra -Wno-unused-parameter -std=gnu99 -fwrapv -fno-strict-aliasing
LIBS = -lpspgum -lpspgu -lpsprtc -lm

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Tap Battle PSP
BUILD_PRX = 1
# Alvo: PSP-2000/3000/Go e PPSSPP (52 MB). O SDK atual grava MEMSIZE=2 no PARAM.SFO, que o PPSSPP
# ignora (so aceita 1): sem isto o heap fica em ~18 MB.
PSP_LARGE_MEMORY = 1
# psp-fixup-imports fica ligado (padrao do build.mak); sem ele o PPSSPP 1.20.4 da "Invalid instruction".

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

# Regenerar PARAM.SFO sempre: um PARAM.SFO antigo na pasta mantinha o MEMSIZE errado.
.PHONY: PARAM.SFO
