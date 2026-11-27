# Build PSP (PSPSDK). Uso: make            -> EBOOT.PBP
# Build PC  (testes):     make -f Makefile.host
TARGET = tapbattle

SRC_COMMON = src/main.c \
	src/platform/plat_common.c src/platform/gfx_common.c \
	src/game/graphics2d.c src/game/keydata.c src/game/gametimer.c src/game/structs.c \
	src/game/gamedata.c src/game/texture.c src/game/glrender.c src/game/utility.c
SRC_PSP = src/platform/plat_psp.c src/platform/gfx_gu.c src/platform/input_psp.c

OBJS = $(SRC_COMMON:.c=.o) $(SRC_PSP:.c=.o)

INCDIR = src third_party
# -fwrapv: overflow de int definido (igual ao Java). -fno-strict-aliasing: leitura de buffers.
CFLAGS = -O2 -G0 -Wall -Wextra -Wno-unused-parameter -std=gnu99 -fwrapv -fno-strict-aliasing
LIBS = -lpspgum -lpspgu -lpsprtc -lm

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Tap Battle PSP
BUILD_PRX = 1

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
