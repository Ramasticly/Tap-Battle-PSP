/* main.c - ponto de entrada (PSP e PC): inicializa a plataforma e roda a casca do jogo (app.c).
 *
 * PC: TB_ASSETS, TB_DATA, TB_FONT=<jpn0.pgf>, TB_FRAMES=<quadros> (padrao 1), TB_SHOT=<captura.ppm>,
 *     TB_INPUT="quadro:botoes,..." (entrada roteirizada), TB_PAC=<pac> (modo visualizador).
 * PSP: emushot.txt na pasta do jogo com um numero de quadro = captura no PPSSPP. */
#include "platform/plat.h"
#include "platform/gfx.h"
#include "platform/input.h"
#include "platform/audio.h"
#include "game/app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef TB_SDL
#include <SDL3/SDL_main.h>   /* PC jogavel: no Windows vira WinMain */
#endif
#ifdef __PSP__
#include <pspkernel.h>
PSP_MODULE_INFO("TapBattle", PSP_MODULE_USER, 0, 1);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(-1024);
void plat_set_base_from_argv0(const char *argv0);
#endif

static int read_shot_frame(void) {
    int32_t len;
    uint8_t *b = plat_read_file(plat_path(plat_base_dir(), "emushot.txt"), &len);
    if (!b) return -1;
    char tmp[16] = {0};
    memcpy(tmp, b, len < 15 ? (size_t)len : 15);
    free(b);
    return atoi(tmp);
}

int main(int argc, char **argv) {
#ifdef __PSP__
    plat_set_base_from_argv0(argc > 0 ? argv[0] : NULL);
#else
    (void)argc; (void)argv;
#endif
    if (!plat_init()) return 1;
    if (!gfx_init()) { plat_log("main", "gfx_init falhou"); return 1; }
    input_init();
    if (!audio_init()) plat_log("main", "audio_init falhou (seguindo sem som)");
    App_Create();
    App_Resume();   /* como no Android: onCreate -> onResume (o TCBManajer cria as StringTexture ao ver bResume) */

#ifndef __PSP__
    const char *fe = getenv("TB_FRAMES");
#ifdef TB_SDL
    int max_frames = fe ? atoi(fe) : 0;   /* jogavel: roda ate fechar a janela */
#else
    int max_frames = fe ? atoi(fe) : 1;
#endif
    const char *shot = getenv("TB_SHOT");
    /* TB_SHOT_EVERY=N: grava shot_<quadro>.ppm a cada N quadros (pasta TB_SHOT_DIR, padrao TB_DATA) */
    const char *se = getenv("TB_SHOT_EVERY");
    int shot_every = se ? atoi(se) : 0;
    const char *shot_dir = getenv("TB_SHOT_DIR");
    if (!shot_dir) shot_dir = plat_data_dir();
#endif
    int shot_frame = read_shot_frame();
    InputState in;
    memset(&in, 0, sizeof in);
    for (int frame = 0; plat_running() && !App_Finished(); frame++) {
        switch (plat_lifecycle_poll()) {
        case PLAT_EVENT_PAUSE: App_Pause(); break;
        case PLAT_EVENT_RESUME: App_Resume(); break;
        default: break;
        }
        input_poll(&in);
        App_Frame(&in);
        plat_frame_tick();
        if (frame == shot_frame) plat_debug_screenshot();
#ifndef __PSP__
        if (shot_every > 0 && frame % shot_every == 0) {
            char fn[64];
            snprintf(fn, sizeof fn, "shot_%05d.ppm", frame);
            gfx_save_screenshot(plat_path(shot_dir, fn));
        }
        if (max_frames > 0 && frame + 1 >= max_frames) {
            if (shot) gfx_save_screenshot(shot);
            break;
        }
#endif
    }
    App_Destroy();
    audio_shutdown();
    gfx_shutdown();
    plat_shutdown();
    return 0;
}
