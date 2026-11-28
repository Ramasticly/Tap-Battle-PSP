/* plat_host.c - plataforma PC (testes sem emulador). Diretorios via variaveis de ambiente:
 *   TB_ASSETS (padrao ./assets) e TB_DATA (padrao ./data). */
#ifndef __PSP__
#include "plat.h"
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>
#include <pthread.h>
#include <malloc.h>
#include <stdio.h>

static const char *g_assets, *g_data;
static int64_t g_t0;
volatile int g_host_quit;

/* O jogo vem do Java (GC): memoria nao liberada na saida e esperada; o ASan segue checando o resto. */
const char *__asan_default_options(void) { return "detect_leaks=0"; }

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
int64_t plat_micros(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}
void plat_sleep_ms(int ms) {
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}
void plat_debug_screenshot(void) {}

int plat_lifecycle_poll(void) {
    static int frame, pause_at = -2, resume_at = -2;
    if (pause_at == -2) {
        const char *e = getenv("TB_PAUSE");
        pause_at = resume_at = -1;
        if (e) sscanf(e, "%d:%d", &pause_at, &resume_at);
    }
    int f = frame++;
    if (f == pause_at) return PLAT_EVENT_PAUSE;
    if (f == resume_at) return PLAT_EVENT_RESUME;
    return PLAT_EVENT_NONE;
}

struct PlatMutex { pthread_mutex_t m; };
PlatMutex *plat_mutex_create(void) {
    PlatMutex *m = (PlatMutex *)malloc(sizeof *m);
    if (m) pthread_mutex_init(&m->m, NULL);
    return m;
}
void plat_mutex_lock(PlatMutex *m) { if (m) pthread_mutex_lock(&m->m); }
void plat_mutex_unlock(PlatMutex *m) { if (m) pthread_mutex_unlock(&m->m); }
void plat_mutex_destroy(PlatMutex *m) { if (m) { pthread_mutex_destroy(&m->m); free(m); } }

/* No PC nao ha limite real: devolve o negativo do que o malloc tem em uso (para acompanhar o
 * crescimento no log: quanto mais negativo, mais memoria o jogo segura). */
size_t __sanitizer_get_current_allocated_bytes(void) __attribute__((weak));   /* ASan */
int64_t plat_free_mem(void) {
    if (__sanitizer_get_current_allocated_bytes) return -(int64_t)__sanitizer_get_current_allocated_bytes();
    struct mallinfo2 mi = mallinfo2();
    return -(int64_t)mi.uordblks;
}

void plat_date(int *year, int *month, int *day) {
    time_t t = time(NULL);
    struct tm lt;
    localtime_r(&t, &lt);
    *year = lt.tm_year + 1900; *month = lt.tm_mon + 1; *day = lt.tm_mday;
}
const char *plat_base_dir(void) { return "."; }
const char *plat_assets_dir(void) { return g_assets; }
const char *plat_data_dir(void) { return g_data; }
#endif
