/* utility.c - port das partes de arquivo de Utility.java. */
#include "utility.h"
#include "jrt.h"
#include "../platform/plat.h"
#include "asset_alias.h"
#include <stdio.h>
#include <string.h>

/* Le um arquivo inteiro como array Java (NULL se nao existir). */
static int8_t *read_jarr(const char *path) {
    int32_t len = 0;
    uint8_t *buf = plat_read_file(path, &len);
    if (!buf) return NULL;
    int8_t *a = JNEW(int8_t, len);
    if (a) memcpy(a, buf, (size_t)len);
    free(buf);
    return a;
}

static bool ends_with(const char *s, const char *suf) {
    size_t n = strlen(s), m = strlen(suf);
    return n >= m && strcmp(s + n - m, suf) == 0;
}

/* "x.png" -> "x.ptx" se existir (saida do conversor); senao o proprio nome. */
static const char *asset_name(const char *name, char *alt, size_t cap) {
    size_t n = strlen(name);
    if (ends_with(name, ".png") && n < cap) {
        memcpy(alt, name, n - 4);
        memcpy(alt + n - 4, ".ptx", 5);
        if (asset_available(alt)) return alt;
    }
    return name;
}

static const char *asset_path(const char *name) {
    char alt[128];
    return asset_resolve(asset_name(name, alt, sizeof alt));
}

static int8_t *read_asset(const char *name) {
    int8_t *a = read_jarr(asset_path(name));
    if (!a) LOGI("Utility", "asset ausente: %s", name);
    return a;
}

int8_t *Utility_readDataFile(const char *name) {
    if (strcmp(name, "save.bin") == 0) {
        char dp[512];   /* copia: plat_path usa buffer rotativo, que as chamadas abaixo reutilizam */
        snprintf(dp, sizeof dp, "%s", plat_path(plat_data_dir(), name));
        if (!plat_file_exists(dp)) {
            int8_t *def = read_asset(name);
            if (!def) return NULL;                       /* Java: IOException -> null */
            Utility_writeDataFile(name, def);
            jarr_free(def);
        }
        return read_jarr(dp);
    }
    return read_asset(name);
}

int8_t *Utility_readDataFilePart(const char *name, int32_t offset, int32_t size) {
    int8_t *zx = JNEW(int8_t, size);
    int32_t got;
    uint8_t *b = plat_read_file_part(asset_path(name), offset, size, &got);
    if (b && zx) memcpy(zx, b, (size_t)(got < size ? got : size));
    free(b);
    return zx;
}

int8_t *Utility_readDataRaw(const char *name) { return Utility_readDataFile(name); }

bool Utility_writeDataFile(const char *name, const int8_t *w) {
    return plat_write_file(plat_path(plat_data_dir(), name), (const uint8_t *)w, JLEN(w));
}

bool Utility_writeDataFileAt(const char *name, const int8_t *w, int32_t dataOffset, int32_t dataLength, int32_t outOffset) {
    int32_t len = JLEN(w);
    if (dataOffset + dataLength > len) dataLength = len - dataOffset;
    if (dataLength <= 0) return false;
    return plat_write_file_at(plat_path(plat_data_dir(), name), (const uint8_t *)w + dataOffset, dataLength, outOffset);
}

bool Utility_checkFile(const char *name) {
    char alt[128];
    return asset_available(asset_name(name, alt, sizeof alt));
}

bool Utility_deleteFile(const char *name) { return plat_delete_file(plat_path(plat_data_dir(), name)); }

const char *Utility_InttoString(int32_t len, int32_t val) {
    static char ring[8][48];
    static int idx;
    char tmp[48];
    snprintf(tmp, sizeof tmp, "0000000000000000%d", (int)val);
    size_t n = strlen(tmp);
    if (len < 0) len = 0;
    if ((size_t)len > n) len = (int32_t)n;   /* Java lancaria excecao; aqui devolve tudo */
    char *out = ring[idx++ & 7];
    memcpy(out, tmp + n - (size_t)len, (size_t)len + 1);
    return out;
}

static int32_t u8(const int8_t *d, int32_t i) { return d[i] & 255; }
static int32_t le32(const int8_t *d, int32_t i) {
    return u8(d, i) + (u8(d, i + 1) << 8) + (u8(d, i + 2) << 16) + (u8(d, i + 3) << 24);
}

int8_t *Utility_getPackBinary(const int8_t *data, int32_t no) {
    if (!data) return NULL;
    int32_t pos = (no << 3) + 2;
    int32_t dpos = le32(data, pos), dsize = le32(data, pos + 4);
    int32_t base = ((u8(data, 0) + (u8(data, 1) << 8)) << 3) + 2;
    if (dsize < 0 || dpos < 0 || base + dpos + dsize > JLEN(data)) return NULL;
    int8_t *buf = JNEW(int8_t, dsize);
    if (buf) memcpy(buf, data + base + dpos, (size_t)dsize);
    return buf;
}

int32_t Utility_getPackCount(const int8_t *data, int32_t offset) { return u8(data, offset) + (u8(data, offset + 1) << 8); }

int32_t Utility_getPackPos(const int8_t *data, int32_t no, int32_t offset) {
    int32_t dcnt = u8(data, offset) + (u8(data, offset + 1) << 8);
    int32_t p = offset + (no << 3) + 2;
    return le32(data, p) + ((dcnt << 3) + 2 + offset);
}

int32_t Utility_getPackSize(const int8_t *data, int32_t no, int32_t offset) {
    return le32(data, offset + 2 + (no << 3) + 4);
}
