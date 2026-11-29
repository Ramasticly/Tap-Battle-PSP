/* plat_common.c - partes de plat.h que usam apenas stdio (servem para PSP e PC). */
#include "plat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#ifdef _WIN32
#include <windows.h>
#include <wchar.h>

static wchar_t *to_wide(const char *s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w = n > 0 ? (wchar_t *)malloc((size_t)n * sizeof *w) : NULL;
    if (w) MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    return w;
}
#endif

FILE *plat_fopen(const char *path, const char *mode) {
#ifdef _WIN32
    wchar_t *wp = to_wide(path), *wm = to_wide(mode);
    FILE *f = (wp && wm) ? _wfopen(wp, wm) : NULL;
    free(wp); free(wm);
    return f;
#else
    return fopen(path, mode);
#endif
}

const char *plat_path(const char *dir, const char *name) {
    static char ring[8][512];
    static int idx;
    char *b = ring[idx++ & 7];
    snprintf(b, sizeof ring[0], "%s/%s", dir, name);
    return b;
}

uint8_t *plat_read_file_part(const char *path, int32_t offset, int32_t size, int32_t *out_size) {
    if (out_size) *out_size = 0;
    FILE *f = plat_fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    if (size < 0 || offset + (long)size > len) size = (int32_t)(len - offset);
    if (offset < 0 || size < 0) { fclose(f); return NULL; }
    uint8_t *buf = (uint8_t *)malloc(size > 0 ? (size_t)size : 1);
    if (!buf) {
        plat_log("plat", "sem memoria para ler %s (%ld bytes, heap em uso %lld KB)", path, (long)size,
                 (long long)(plat_heap_used() / 1024));
        fclose(f);
        return NULL;
    }
    fseek(f, offset, SEEK_SET);
    size_t got = size > 0 ? fread(buf, 1, (size_t)size, f) : 0;
    fclose(f);
    if (out_size) *out_size = (int32_t)got;
    return buf;
}

uint8_t *plat_read_file(const char *path, int32_t *out_size) {
    return plat_read_file_part(path, 0, -1, out_size);
}

bool plat_write_file(const char *path, const uint8_t *data, int32_t size) {
    FILE *f = plat_fopen(path, "wb");
    if (!f) return false;
    size_t w = size > 0 ? fwrite(data, 1, (size_t)size, f) : 0;
    fclose(f);
    return (int32_t)w == size;
}

bool plat_write_file_at(const char *path, const uint8_t *data, int32_t size, int32_t offset) {
    FILE *f = plat_fopen(path, "r+b");
    if (!f) f = plat_fopen(path, "w+b");
    if (!f) return false;
    fseek(f, offset, SEEK_SET);
    size_t w = size > 0 ? fwrite(data, 1, (size_t)size, f) : 0;
    fclose(f);
    return (int32_t)w == size;
}

bool plat_file_exists(const char *path) {
    FILE *f = plat_fopen(path, "rb");
    if (!f) return false;
    fclose(f);
    return true;
}

bool plat_delete_file(const char *path) {
#ifdef _WIN32
    wchar_t *wp = to_wide(path);
    bool ok = wp && _wremove(wp) == 0;
    free(wp);
    return ok;
#else
    return remove(path) == 0;
#endif
}

void plat_log(const char *tag, const char *fmt, ...) {
    static FILE *lf;
    char msg[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    if (!lf) lf = plat_fopen(plat_path(plat_data_dir(), "log.txt"), "w");
    if (lf) { fprintf(lf, "[%lld] %s: %s\n", (long long)plat_millis(), tag, msg); fflush(lf); }
#ifndef __PSP__
    fprintf(stderr, "%s: %s\n", tag, msg);
#endif
}
