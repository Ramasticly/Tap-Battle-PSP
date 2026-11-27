/* plat_psp.c - plataforma PSP: callbacks de saida (HOME), tempo e diretorios em ms0:. */
#ifdef __PSP__
#include "plat.h"
#include <pspkernel.h>
#include <psprtc.h>
#include <pspiofilemgr.h>
#include <string.h>
#include <stdio.h>

static volatile int g_running = 1;
static char g_base[256], g_assets[300], g_data[300];
static uint64_t g_tick0;
static uint32_t g_tick_res;

static int exit_cb(int a, int b, void *c) { (void)a; (void)b; (void)c; g_running = 0; return 0; }
static int cb_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    int cb = sceKernelCreateCallback("exit", exit_cb, NULL);
    sceKernelRegisterExitCallback(cb);
    sceKernelSleepThreadCB();
    return 0;
}

/* Diretorio do EBOOT: o argv[0] vem como "ms0:/PSP/GAME/TCB/EBOOT.PBP". */
void plat_set_base_from_argv0(const char *argv0) {
    if (!argv0) return;
    strncpy(g_base, argv0, sizeof g_base - 1);
    char *slash = strrchr(g_base, '/');
    if (slash) *slash = 0;
}

bool plat_init(void) {
    int th = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, 0);
    if (th >= 0) sceKernelStartThread(th, 0, 0);
    if (!g_base[0]) strcpy(g_base, "ms0:/PSP/GAME/TCB");
    snprintf(g_assets, sizeof g_assets, "%s/assets", g_base);
    snprintf(g_data, sizeof g_data, "%s/data", g_base);
    sceIoMkdir(g_data, 0777);
    g_tick_res = sceRtcGetTickResolution();
    sceRtcGetCurrentTick(&g_tick0);
    return true;
}
void plat_shutdown(void) { sceKernelExitGame(); }
bool plat_running(void) { return g_running; }
int64_t plat_millis(void) {
    uint64_t t;
    sceRtcGetCurrentTick(&t);
    return (int64_t)((t - g_tick0) * 1000ULL / g_tick_res);
}
void plat_sleep_ms(int ms) { if (ms > 0) sceKernelDelayThread((SceUInt)ms * 1000); }
void plat_debug_screenshot(void) {
    /* Comando de depuracao do PPSSPP; numa PSP real o dispositivo nao existe e a chamada falha. */
    sceIoDevctl("kemulator:", 0x20, NULL, 0, NULL, 0);
}
const char *plat_base_dir(void) { return g_base; }
const char *plat_assets_dir(void) { return g_assets; }
const char *plat_data_dir(void) { return g_data; }
#endif
