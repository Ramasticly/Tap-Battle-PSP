/* plat_sdl.c - plataforma do PC jogavel (Windows e Linux), sobre SDL3.
 * Pastas relativas ao executavel: assets/ (do conversor), data/ (save e log), font/jpn0.pgf.
 * TB_ASSETS / TB_DATA sobrescrevem. A fila de eventos do SDL e esvaziada aqui uma vez por quadro
 * (plat_lifecycle_poll): fechar a janela encerra, minimizar pausa (onPause), F11 e Alt+Enter
 * alternam tela cheia; eventos de controle e mouse seguem para input_sdl.c. */
#ifdef TB_SDL
#include "plat.h"
#include "sdl_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef __linux__
#include <malloc.h>
#endif

static char g_base[1024], g_assets[1024], g_data[1024];
static bool g_quit;
static int g_pending = PLAT_EVENT_NONE;
static bool g_fixed_clock;   /* TB_FIXED_CLOCK=1: relogio do jogo avanca 1/60 s por quadro (testes) */
static int64_t g_virt_us;
static uint64_t g_t0;

static void set_dir(char *dst, const char *env, const char *sub) {
    const char *e = getenv(env);
    if (e) snprintf(dst, 1024, "%s", e);
    else snprintf(dst, 1024, "%s%s", g_base, sub);
    size_t n = strlen(dst);
    if (n > 1 && (dst[n - 1] == '/' || dst[n - 1] == '\\')) dst[n - 1] = 0;
}

bool plat_init(void) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return false;
    }
    const char *b = SDL_GetBasePath();
    snprintf(g_base, sizeof g_base, "%s", b ? b : "./");
    set_dir(g_assets, "TB_ASSETS", "assets");
    set_dir(g_data, "TB_DATA", "data");
    SDL_CreateDirectory(g_data);
    const char *fc = getenv("TB_FIXED_CLOCK");
    g_fixed_clock = fc && atoi(fc) != 0;
    g_t0 = SDL_GetTicksNS();
    return true;
}

void plat_shutdown(void) { SDL_Quit(); }
bool plat_running(void) { return !g_quit; }

void plat_frame_tick(void) { if (g_fixed_clock) g_virt_us += 1000000 / 60; }
int64_t plat_millis(void) { return g_fixed_clock ? g_virt_us / 1000 : (int64_t)((SDL_GetTicksNS() - g_t0) / 1000000); }
int64_t plat_micros(void) { return (int64_t)(SDL_GetTicksNS() / 1000); }
void plat_sleep_ms(int ms) {
    if (g_fixed_clock) { g_virt_us += (int64_t)ms * 1000; return; }
    SDL_Delay((Uint32)(ms > 0 ? ms : 0));
}
void plat_debug_screenshot(void) {}

int plat_lifecycle_poll(void) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_EVENT_QUIT: g_quit = true; break;
        case SDL_EVENT_WINDOW_MINIMIZED: g_pending = PLAT_EVENT_PAUSE; break;
        case SDL_EVENT_WINDOW_RESTORED: if (g_pending == PLAT_EVENT_PAUSE) g_pending = PLAT_EVENT_NONE;
                                        else g_pending = PLAT_EVENT_RESUME;
                                        break;
        case SDL_EVENT_KEY_DOWN:
            if (!e.key.repeat && (e.key.key == SDLK_F11 ||
                                  (e.key.key == SDLK_RETURN && (e.key.mod & SDL_KMOD_ALT))))
                sdl_toggle_fullscreen();
            break;
        default: sdl_input_event(&e); break;
        }
    }
    int r = g_pending;
    g_pending = PLAT_EVENT_NONE;
    return r;
}

struct PlatMutex { SDL_Mutex *m; };
PlatMutex *plat_mutex_create(void) {
    PlatMutex *m = (PlatMutex *)malloc(sizeof *m);
    if (m) m->m = SDL_CreateMutex();
    return m;
}
void plat_mutex_lock(PlatMutex *m) { if (m) SDL_LockMutex(m->m); }
void plat_mutex_unlock(PlatMutex *m) { if (m) SDL_UnlockMutex(m->m); }
void plat_mutex_destroy(PlatMutex *m) { if (m) { SDL_DestroyMutex(m->m); free(m); } }

int64_t plat_heap_used(void) {
#ifdef __linux__
    struct mallinfo2 mi = mallinfo2();
    return (int64_t)mi.uordblks;
#else
    return 0;   /* sem equivalente simples no Windows; so aparece no log */
#endif
}

void plat_date(int *year, int *month, int *day) {
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    *year = lt->tm_year + 1900; *month = lt->tm_mon + 1; *day = lt->tm_mday;
}

const char *plat_base_dir(void) {
    static char b[1024];
    if (!b[0]) {
        snprintf(b, sizeof b, "%s", g_base);
        size_t n = strlen(b);
        if (n > 1 && (b[n - 1] == '/' || b[n - 1] == '\\')) b[n - 1] = 0;
    }
    return b;
}
const char *plat_assets_dir(void) { return g_assets; }
const char *plat_data_dir(void) { return g_data; }

typedef struct { void (*cb)(const char *, void *); void *ud; const char *dir; int n; } ListCtx;
static SDL_EnumerationResult list_one(void *ud, const char *dirname, const char *fname) {
    ListCtx *c = (ListCtx *)ud;
    char p[2048];
    snprintf(p, sizeof p, "%s/%s", c->dir, fname);
    SDL_PathInfo info;
    if (SDL_GetPathInfo(p, &info) && info.type == SDL_PATHTYPE_FILE) { c->cb(fname, c->ud); c->n++; }
    (void)dirname;
    return SDL_ENUM_CONTINUE;
}
int plat_list_dir(const char *dir, void (*cb)(const char *name, void *ud), void *ud) {
    ListCtx c = { cb, ud, dir, 0 };
    if (!SDL_EnumerateDirectory(dir, list_one, &c)) return -1;
    return c.n;
}
#endif
