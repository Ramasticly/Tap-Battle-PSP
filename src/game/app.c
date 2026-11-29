/* app.c - ver app.h. */
#include "app.h"
#include "tcbm_iface.h"
#include "graphics2d.h"
#include "glrender.h"
#include "psp_input.h"
#include "soundeffect.h"
#include "stringtexture.h"
#include "stubs.h"
#include "../platform/gfx.h"
#include "../platform/plat.h"
#include <stdlib.h>
#include <string.h>

/* Estatisticas de desempenho (fase F): a cada STAT_FRAMES quadros uma linha no log. */
#define STAT_FRAMES 300
typedef struct { int64_t sum, max; int n; int64_t frame_sum, frame_max, last_end; uint32_t tris0, draws0; } Stats;

static struct {
    Stats st;
    GlobalWork gw;
    TCBManajer *tm;
    PspInput pin;
    PgfFont *font;
    bool finished;
    bool disposed;
} A;

GlobalWork *App_GlobalWork(void) { return &A.gw; }   /* Utility.GetGlobalWork() */

bool App_Create(void) {
    GlobalWork_New(&A.gw);
    A.gw.iLocale = 0;                                  /* getLocale(): sempre 0 */
    G2D_Init();
    /* fonte do firmware para o StringTexture (no PC: TB_FONT=<jpn0.pgf>) */
#ifdef __PSP__
    const char *font_path = "flash0:/font/jpn0.pgf";
#else
    const char *font_path = getenv("TB_FONT");
    if (!font_path) font_path = plat_path(plat_base_dir(), "font/jpn0.pgf");   /* PC: ao lado do executavel */
#endif
    A.font = font_path ? pgf_load(font_path) : NULL;
    LOGI("app", "fonte %s: %s", font_path ? font_path : "(nenhuma)", A.font ? "ok" : "falhou");
    StringTexture_SetFont(A.font);

    /* AndroidGLView.setGlobalWork -> AndroidGLRender.setGlobalWork -> tm.Init */
    A.tm = TCBManajer_New();
    if (!A.tm || !TCBManajer_Init(A.tm, &A.gw)) A.gw.bThreadActive = false;
    /* onSurfaceChanged -> InitScreen */
    GLRender_InitScreen(&A.gw, GFX_SCREEN_W, GFX_SCREEN_H);
    LOGI("app", "tela logica %dx%d escala %.3f", (int)A.gw.iScreenScalWidth, (int)A.gw.iScreenScalHeight,
         A.gw.fScreenScale);
    PspInput_Init(&A.pin);
    return true;
}

void App_Frame(const InputState *in) {
    if (A.finished) return;
    /* entrada: no Android os toques chegam por eventos; aqui viram toques sinteticos por quadro */
    PspInput_Update(&A.pin, in, &A.gw, A.tm ? TCBManajer_GetController(A.tm) : NULL);

    gfx_begin_frame();
    if (!A.gw.bThreadActive) {
        if (A.tm && !A.disposed) { TCBManajer_Dispose(A.tm, &A.gw); A.disposed = true; }
        A.finished = true;                             /* ((Activity) context).finish() */
    } else if (A.gw.bAppPause || A.gw.iPauseWait > 0) {
        if (A.gw.iPauseWait == 3) A.gw.bAppPause = false;
        A.gw.iPauseWait--;
        G2D_clear();
    } else if (!A.gw.bRenderStop && !Logue_deuerro) {
        int64_t t0 = plat_micros();
        TCBManajer_Run(A.tm, &A.gw);
        int64_t dt = plat_micros() - t0;
        A.st.sum += dt;
        if (dt > A.st.max) A.st.max = dt;
        PspInput_DrawCursor(&A.pin, &A.gw);
    }
    gfx_end_frame();

    /* tempo total do quadro (inclui a espera do vblank no PSP) */
    int64_t now = plat_micros();
    if (A.st.last_end) {
        int64_t ft = now - A.st.last_end;
        A.st.frame_sum += ft;
        if (ft > A.st.frame_max) A.st.frame_max = ft;
    }
    A.st.last_end = now;
    if (++A.st.n >= STAT_FRAMES) {
        LOGI("stats", "Run: media %.2f ms, pico %.2f ms | quadro: media %.2f ms, pico %.2f ms | desenho: %u lotes, %u tri/quadro | heap em uso %lld KB, texturas %u KB | md %d",
             A.st.sum / 1000.0 / A.st.n, A.st.max / 1000.0, A.st.frame_sum / 1000.0 / A.st.n, A.st.frame_max / 1000.0,
             (unsigned)((g_gfx_draws - A.st.draws0) / A.st.n), (unsigned)((g_gfx_tris - A.st.tris0) / A.st.n),
             (long long)(plat_heap_used() / 1024), (unsigned)(gfx_tex_bytes() / 1024), A.tm ? TCBManajer_DebugState(A.tm) : -1);
        memset(&A.st, 0, sizeof A.st);
        A.st.last_end = now;
        A.st.draws0 = g_gfx_draws;
        A.st.tris0 = g_gfx_tris;
    }
}

bool App_Finished(void) { return A.finished; }

void App_Pause(void) {
    /* Activity.onPause -> AndroidGLView.onPause */
    A.gw.bResume = false;
    A.gw.iPauseWait = 3;
    A.gw.bAppPause = true;
    SoundEffect_stopBgm();
}

void App_Resume(void) {
    /* Activity.onResume: gw.Init(), getLocale(); AndroidGLView.onResume: bResume = true, para a trilha
     * (o TCBManajer chama resumeBGM ao ver bResume). */
    GlobalWork_Init(&A.gw);
    A.gw.iLocale = 0;
    A.gw.bResume = true;
    SoundEffect_stopBgm();
}

void App_Destroy(void) {
    /* Activity.onDestroy */
    SoundEffect_dispose();
    if (A.tm && !A.disposed) { TCBManajer_Dispose(A.tm, &A.gw); A.disposed = true; }
    free(A.tm);
    A.tm = NULL;
    BluetoothManajer_dispose(BluetoothManajer_getInstance());
    BluetoothManajer_clearInstance();
    G2D_dispose();
    StringTexture_SetFont(NULL);
    pgf_free(A.font);
    A.font = NULL;
}
