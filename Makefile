# Build PSP (PSPSDK). Uso: make            -> EBOOT.PBP
# Build PC  (testes):     make -f Makefile.host
TARGET = tapbattle

# TCBM=gen (padrao): TCBManajer traduzido; TCBM=stub: cena de teste provisoria.
TCBM ?= gen
ifeq ($(TCBM),stub)
TCBM_SRC = src/game/tcbm_stub.c
else
TCBM_SRC = src/game/tcbm/tcbm_gen.c src/game/tcbm/tcbm_rt.c src/game/tcbm/tcbm_glue.c
endif

# CHECKED=1: depuracao - todo acesso a array/objeto do codigo gerado e checado e vira excecao
# "Java" (log com a linha), em vez de acesso invalido a memoria. Padrao 0 (desempenho); os
# executaveis de Final/ usam 1, porque os try/catch do jogo dependem das checagens.
CHECKED ?= 0
ifeq ($(CHECKED),1)
CHECKED_FLAGS = -DTCBM_CHECKED_ALL
endif

SRC_COMMON = src/main.c \
	src/platform/plat_common.c src/platform/gfx_common.c \
	src/game/graphics2d.c src/game/keydata.c src/game/gametimer.c src/game/structs.c \
	src/game/gamedata.c src/game/texture.c src/game/glrender.c src/game/utility.c src/game/jstring.c src/game/sjis_table.c src/game/controller.c src/game/psp_input.c src/game/pgf.c src/game/stringtexture.c src/game/soundeffect.c src/platform/audio_mix.c src/platform/input_script.c src/game/asset_alias.c src/game/stubs.c src/game/androidgltexture.c src/game/app.c $(TCBM_SRC)
SRC_PSP = src/platform/plat_psp.c src/platform/gfx_gu.c src/platform/input_psp.c src/platform/audio_psp.c

OBJS = $(SRC_COMMON:.c=.o) $(SRC_PSP:.c=.o)

INCDIR = src third_party
# -fwrapv: overflow de int definido (igual ao Java). -fno-strict-aliasing: leitura de buffers.
CFLAGS = -O2 -G0 -Wall -Wextra -Wno-unused-parameter -std=gnu99 -fwrapv -fno-strict-aliasing $(CHECKED_FLAGS) \
	-MMD -MP   # dependencias de cabecalho (.d): mudar um .h recompila quem o inclui
LIBS = -lpspgum -lpspgu -lpsprtc -lpspaudio -lpsppower -lm

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Tap Battle PSP
BUILD_PRX = 1
# Imagens/som do XMB (opcional, fora do git): coloque em psp_package/ os arquivos que existirem.
PKG = psp_package
ifneq ($(wildcard $(PKG)/ICON0.PNG),)
PSP_EBOOT_ICON = $(PKG)/ICON0.PNG
endif
ifneq ($(wildcard $(PKG)/ICON1.PMF),)
PSP_EBOOT_ICON1 = $(PKG)/ICON1.PMF
endif
ifneq ($(wildcard $(PKG)/PIC0.PNG),)
PSP_EBOOT_UNKPNG = $(PKG)/PIC0.PNG
endif
ifneq ($(wildcard $(PKG)/PIC1.PNG),)
PSP_EBOOT_PIC1 = $(PKG)/PIC1.PNG
endif
ifneq ($(wildcard $(PKG)/SND0.AT3),)
PSP_EBOOT_SND0 = $(PKG)/SND0.AT3
endif
# Alvo: PSP-2000/3000/Go e PPSSPP (52 MB). O SDK atual grava MEMSIZE=2 no PARAM.SFO, que o PPSSPP
# ignora (so aceita 1): sem isto o heap fica em ~18 MB.
PSP_LARGE_MEMORY = 1
# psp-fixup-imports fica ligado (padrao do build.mak); sem ele o PPSSPP 1.20.4 da "Invalid instruction".

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

# Regenerar PARAM.SFO sempre: um PARAM.SFO antigo na pasta mantinha o MEMSIZE errado.
.PHONY: PARAM.SFO

# Trocar CHECKED (ou TCBM) recompila tudo: cada configuracao tem seu arquivo-marcador.
FLAGS_STAMP = .flags_psp_$(CHECKED)_$(TCBM)
$(OBJS): $(FLAGS_STAMP)
-include $(OBJS:.o=.d)

$(FLAGS_STAMP):
	rm -f .flags_psp_*
	touch $@
