/* plat_host.c - plataforma PC (testes sem emulador). Diretorios via variaveis de ambiente:
 *   TB_ASSETS (padrao ./assets) e TB_DATA (padrao ./data). */
#ifndef __PSP__
#include "plat.h"
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>

static const char *g_assets, *g_data;
static int64_t g_t0;
volatile int g_host_quit;

static int64_t now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

bool plat_init(void) {
    g_assets = getenv("TB_ASSETS");
    if (!g_assets) g_assets = "assets";
    g_data = getenv("TB_DATA");
    if (!g_data) g_data = "data";
    mkdir(g_data, 0755);
    g_t0 = now_ms();
    return true;
}
void plat_shutdown(void) {}
bool plat_running(void) { return !g_host_quit; }
int64_t plat_millis(void) { return now_ms() - g_t0; }
void plat_sleep_ms(int ms) {
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}
void plat_debug_screenshot(void) {}
const char *plat_base_dir(void) { return "."; }
const char *plat_assets_dir(void) { return g_assets; }
const char *plat_data_dir(void) { return g_data; }
#endif
