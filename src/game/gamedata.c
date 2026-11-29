/* gamedata.c - port de GameData.java. */
#include "gamedata.h"
#include "jrt.h"
#include "texture.h"
#include "../platform/plat.h"
#include "asset_alias.h"
#include "../platform/gfx.h"
#include <stdio.h>

#define T_PNG 0x706e6700
#define T_PTX 0x70747800   /* textura PSP (conversor de assets) */
#define T_ACT 0x61637400
#define T_BIN 0x62696e00
#define T_CNV 0x636e7600
#define T_DAC 0x64616300
#define T_SPR 0x73707200
#define T_WAV 0x77617600

/* ---------------- SpriteData ---------------- */

int8_t *SpriteData_getData(SpriteData *s) { return s->pData; }

bool SpriteData_Init(SpriteData *s, GlobalWork *gw, int32_t off, const uint8_t *src, int32_t len) {
    SpriteData_Clear(s, gw);
    if (!src || off + 2 > len) return false;
    int32_t count = rd_u16(src + off);
    for (int32_t i = 0; i < count; i++) {
        int32_t pos = off + (i << 4) + 2;
        if (pos + 12 > len) return false;
        int32_t size = rd_s32(src + pos + 4);
        int32_t dpos = off + ((count << 4) + 2) + rd_s32(src + pos);
        pos += 8;
        if (dpos < 0 || size < 0 || dpos + size > len) return false;   /* Java: excecao -> false */
        if (src[pos] == 'p' && ((src[pos + 1] == 'n' && src[pos + 2] == 'g') ||
                                (src[pos + 1] == 't' && src[pos + 2] == 'x'))) {
            int id = Texture_loadEncoded(src + dpos, size, true);
            if (!id) return false;
            if (s->imageCount < GAMEDATA_IMG_MAX) s->image[s->imageCount++] = id;
        } else if (src[pos] == 'b' && src[pos + 1] == 'i' && src[pos + 2] == 'n') {
            JFREE(s->pData);
            s->pData = JNEW(int8_t, size);
            if (!s->pData) return false;
            memcpy(s->pData, src + dpos, (size_t)size);
        }
    }
    return true;
}

void SpriteData_Clear(SpriteData *s, GlobalWork *gw) {
    (void)gw;
    JFREE(s->pData);
    for (int i = 0; i < s->imageCount; i++) Texture_dispose(s->image[i]);
    s->imageCount = 0;
}

void SpriteData_Dispose(SpriteData *s, GlobalWork *gw) { SpriteData_Clear(s, gw); }

int32_t SpriteData_getImage(SpriteData *s, int no) {
    return (no >= 0 && no < s->imageCount) ? s->image[no] : 0;
}
int32_t SpriteData_getImageWidth(SpriteData *s, int no) {
    return (no >= 0 && no < s->imageCount) ? gfx_tex_width(s->image[no]) : 1;
}
int32_t SpriteData_getImageHeight(SpriteData *s, int no) {
    return (no >= 0 && no < s->imageCount) ? gfx_tex_height(s->image[no]) : 1;
}

/* ---------------- GameData ---------------- */

void GameData_New(GameData *g) { memset(g, 0, sizeof *g); }

GameData *PrivGameData_newGameDataInstance(void) {
    GameData *g = (GameData *)malloc(sizeof(GameData));
    if (g) GameData_New(g);
    return g;
}

bool GameData_InitFile(GameData *g, GlobalWork *gw, const char *name, int cnvType, int loadFilter) {
    snprintf(g->NAME, sizeof g->NAME, "%s", name ? name : "");
    GameData_Dispose(g, gw);
    if (!name || !name[0]) return false;
    char fn[96];
    snprintf(fn, sizeof fn, "%s.pac", name);
    int32_t len;
    uint8_t *buf = plat_read_file(asset_resolve(fn), &len);
    if (!buf) { LOGI("GameData", "arquivo ausente: %s", fn); return false; }
    bool ok = GameData_InitBytes(g, gw, buf, len, cnvType, loadFilter);
    free(buf);
    return ok;
}

static void copy_to(int8_t **dst, const uint8_t *src, int32_t pos, int32_t size) {
    JFREE(*dst);
    *dst = JNEW(int8_t, size);
    if (*dst) memcpy(*dst, src + pos, (size_t)size);
}

static bool binCnv(GameData *g, const uint8_t *src, int32_t off, int32_t size) {
    JFREE(g->piGameData); JFREE(g->piGameDataPos); JFREE(g->piGameDataXSize); JFREE(g->piGameDataYSize);
    if (size < 2) return false;
    g->piGameData = JNEW(int16_t, size);
    for (int32_t i = 0; i < size; i++) g->piGameData[i] = (int16_t)src[off + i];
    const int16_t *d = g->piGameData;
    int32_t m = d[1] << 8 | d[0];
    if (2 + m * 8 > size) return false;
    g->piGameDataPos = JNEW(int32_t, m);
    g->piGameDataXSize = JNEW(int32_t, m);
    g->piGameDataYSize = JNEW(int32_t, m);
    for (int32_t i = 0; i < m; i++) {
        int32_t p = i * 8 + 2;
        g->piGameDataPos[i] = d[p + 3] << 24 | d[p + 2] << 16 | d[p + 1] << 8 | d[p];
        g->piGameDataXSize[i] = d[p + 5] << 8 | d[p + 4];
        g->piGameDataYSize[i] = d[p + 7] << 8 | d[p + 6];
    }
    return true;
}

/* Tipo de dado (indice de data[]) e o cnvType que pede conversao binCnv. */
static bool decodeData(GameData *g, GlobalWork *gw, const uint8_t *src, int32_t len, int32_t pos,
                       int32_t size, uint32_t type, int cnvType, int filter) {
    (void)len;
    switch (type) {
    case T_PNG:
    case T_PTX:
        if (!(filter & 1) && g->imageCount < GAMEDATA_IMG_MAX)
            g->image[g->imageCount++] = Texture_loadEncoded(src + pos, size, true);  /* falha => id 0, como no Java */
        break;
    case T_ACT:
        if (!(filter & 2)) {
            if (cnvType != 1) copy_to(&g->data[1], src, pos, size);
            else if (!binCnv(g, src, pos, size)) { GameData_Dispose(g, gw); return false; }
        }
        break;
    case T_BIN:
        if (!(filter & 4)) {
            if (cnvType != 2) copy_to(&g->data[2], src, pos, size);
            else if (!binCnv(g, src, pos, size)) { GameData_Dispose(g, gw); return false; }
        }
        break;
    case T_CNV:
        if (!(filter & 8)) {
            if (cnvType != 0) copy_to(&g->data[0], src, pos, size);
            else if (!binCnv(g, src, pos, size)) { GameData_Dispose(g, gw); return false; }
        }
        break;
    case T_DAC:
        if (!(filter & 16)) {
            if (cnvType != 3) copy_to(&g->data[3], src, pos, size);
            else if (!binCnv(g, src, pos, size)) { GameData_Dispose(g, gw); return false; }
        }
        break;
    case T_SPR:
        if (!(filter & 32)) {
            if (g->sprite) { SpriteData_Dispose(g->sprite, gw); free(g->sprite); g->sprite = NULL; }
            if (size > 0) {
                g->sprite = (SpriteData *)calloc(1, sizeof(SpriteData));
                SpriteData_Init(g->sprite, gw, pos, src, pos + size);
            }
        }
        break;
    case T_WAV:
        if (g->iSoundCount < GAMEDATA_SOUND_MAX) copy_to(&g->sound[g->iSoundCount++], src, pos, size);
        break;
    default:
        break;
    }
    return true;
}

bool GameData_InitBytes(GameData *g, GlobalWork *gw, const uint8_t *src, int32_t len, int cnvType, int loadFilter) {
    GameData_Dispose(g, gw);
    if (!src || len < 2) return false;
    int32_t count = rd_u16(src);
    for (int32_t i = 0; i < count; i++) {
        int32_t pos = (i << 4) + 2;
        if (pos + 12 > len) return false;
        int32_t size = rd_s32(src + pos + 4);
        int32_t dpos = ((count << 4) + 2) + rd_s32(src + pos);
        pos += 8;
        uint32_t type = (uint32_t)src[pos] << 24 | (uint32_t)src[pos + 1] << 16 | (uint32_t)src[pos + 2] << 8 | src[pos + 3];
        if (dpos < 0 || size < 0 || dpos + size > len) {
            LOGI("GameData", "%s: entrada %d fora do arquivo", g->NAME, (int)i);
            return false;
        }
        if (!decodeData(g, gw, src, len, dpos, size, type, cnvType, loadFilter)) return false;
    }
    return true;
}

void GameData_Dispose(GameData *g, GlobalWork *gw) {
    JFREE(g->piGameData); JFREE(g->piGameDataPos); JFREE(g->piGameDataXSize); JFREE(g->piGameDataYSize);
    if (g->sprite) { SpriteData_Dispose(g->sprite, gw); free(g->sprite); g->sprite = NULL; }
    for (int i = 0; i < GAMEDATA_TYPE_MAX; i++) JFREE(g->data[i]);
    for (int i = 0; i < g->imageCount; i++) Texture_dispose(g->image[i]);
    g->imageCount = 0;
    for (int i = 0; i < GAMEDATA_SOUND_MAX; i++) JFREE(g->sound[i]);
    g->iSoundCount = 0;
}

int32_t GameData_getSoundCount(GameData *g) { return g->iSoundCount; }
int8_t *GameData_getSoundData(GameData *g, int no) { return (no >= 0 && no < GAMEDATA_SOUND_MAX) ? g->sound[no] : NULL; }
int8_t *GameData_getData(GameData *g, int type) { return (type >= 0 && type < GAMEDATA_TYPE_MAX) ? g->data[type] : NULL; }
SpriteData *GameData_getSprite(GameData *g) { return g->sprite; }
int32_t GameData_getImage(GameData *g, int no) { return (no >= 0 && no < g->imageCount) ? g->image[no] : 0; }
int32_t GameData_getImageWidth(GameData *g, int no) {
    return (no >= 0 && no < g->imageCount) ? gfx_tex_width(g->image[no]) : 1;
}
int32_t GameData_getImageHeight(GameData *g, int no) {
    return (no >= 0 && no < g->imageCount) ? gfx_tex_height(g->image[no]) : 1;
}
