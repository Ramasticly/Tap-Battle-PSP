/* asset_alias.c - ver asset_alias.h. */
#include "asset_alias.h"
#include "../platform/plat.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define MAX_RULES 32
static struct { char pat[48], tpl[64]; } g_rules[MAX_RULES];
static int g_nrules = -1;          /* -1 = ainda nao leu */

static void load_rules(void) {
    g_nrules = 0;
    int32_t n = 0;
    char *t = (char *)plat_read_file(plat_path(plat_assets_dir(), "placeholders.txt"), &n);
    if (!t) return;
    char *s = (char *)malloc((size_t)n + 1);
    if (!s) { free(t); return; }
    memcpy(s, t, (size_t)n); s[n] = 0;
    free(t);
    for (char *line = strtok(s, "\r\n"); line && g_nrules < MAX_RULES; line = strtok(NULL, "\r\n")) {
        char pat[48], tpl[64];
        if (line[0] == '#' && line[1] == ' ') continue;          /* comentario */
        if (sscanf(line, "%47s %63s", pat, tpl) != 2) continue;
        snprintf(g_rules[g_nrules].pat, sizeof g_rules[0].pat, "%s", pat);
        snprintf(g_rules[g_nrules].tpl, sizeof g_rules[0].tpl, "%s", tpl);
        g_nrules++;
    }
    free(s);
    LOGI("asset", "placeholders.txt: %d regra(s) de substituto (modo de teste)", g_nrules);
}

/* ---- lista da pasta de assets (so leitura): uma listagem no inicio em vez de abrir arquivo a cada
 * teste de existencia. No PSP cada abertura no Memory Stick custa ~15 ms, e o jogo testa centenas
 * de nomes (personagens 0..89 x 3 arquivos, cartas) ao entrar nos menus. */
static char **g_names;
static int g_nnames, g_cap;
static int g_listed;               /* 0 = ainda nao; 1 = ok; -1 = falhou (usa plat_file_exists) */

static void add_name(const char *name, void *ud) {
    (void)ud;
    if (g_nnames == g_cap) {
        int nc = g_cap ? g_cap * 2 : 256;
        char **nn = (char **)realloc(g_names, (size_t)nc * sizeof *nn);
        if (!nn) return;
        g_names = nn; g_cap = nc;
    }
    char *d = strdup(name);
    if (d) g_names[g_nnames++] = d;
}

/* Sem diferenciar maiusculas: o FAT do PSP nao diferencia, e a listagem devolve nomes 8.3 em
 * maiusculas (SE_00.WAV). */
static int cmp_name(const void *a, const void *b) { return strcasecmp(*(char *const *)a, *(char *const *)b); }

bool asset_exists(const char *name) {
    if (!g_listed) {
        g_listed = plat_list_dir(plat_assets_dir(), add_name, NULL) >= 0 ? 1 : -1;
        if (g_listed > 0) qsort(g_names, (size_t)g_nnames, sizeof *g_names, cmp_name);
        LOGI("asset", "pasta de assets: %d arquivo(s)%s", g_nnames, g_listed > 0 ? "" : " (sem listagem)");
    }
    if (g_listed < 0 || strchr(name, '/')) return plat_file_exists(plat_path(plat_assets_dir(), name));
    return bsearch(&name, g_names, (size_t)g_nnames, sizeof *g_names, cmp_name) != NULL;
}

static int match(const char *pat, const char *name) {
    for (; *pat && *name; pat++, name++) {
        if (*pat == '#') { if (*name < '0' || *name > '9') return 0; }
        else if (*pat != *name) return 0;
    }
    return *pat == 0 && *name == 0;
}

/* Registra cada substituicao uma vez so. */
static void log_once(const char *name, const char *tpl) {
    static char seen[256][24];
    static int nseen;
    for (int i = 0; i < nseen; i++) if (!strcmp(seen[i], name)) return;
    if (nseen < 256) snprintf(seen[nseen++], sizeof seen[0], "%s", name);
    LOGI("asset", "substituto: %s -> %s", name, tpl);
}

const char *asset_resolve(const char *name) {
    if (g_nrules == 0 || asset_exists(name)) return plat_path(plat_assets_dir(), name);
    if (g_nrules < 0) { load_rules(); if (g_nrules == 0) return plat_path(plat_assets_dir(), name); }
    for (int i = 0; i < g_nrules; i++) {
        if (!match(g_rules[i].pat, name)) continue;
        if (!asset_exists(g_rules[i].tpl)) break;
        log_once(name, g_rules[i].tpl);
        return plat_path(plat_assets_dir(), g_rules[i].tpl);
    }
    return plat_path(plat_assets_dir(), name);
}

bool asset_available(const char *name) {
    if (asset_exists(name)) return true;
    if (g_nrules < 0) load_rules();
    for (int i = 0; i < g_nrules; i++)
        if (match(g_rules[i].pat, name)) return asset_exists(g_rules[i].tpl);
    return false;
}
