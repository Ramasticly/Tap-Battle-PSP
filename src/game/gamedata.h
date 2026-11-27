/* gamedata.h - port de GameData.java (+ GameData.SpriteData): leitura dos arquivos .pac.
 *
 * Formato .pac (little-endian):
 *   u16 count
 *   count x { s32 offset; s32 size; char type[4]; u32 reserved }   (16 bytes)
 *   dados; offset relativo ao fim da tabela (2 + count*16)
 * Tipos: "png\0" "act\0" "bin\0" "cnv\0" "dac\0" "spr\0" "wav\0".
 * "spr" contem outro .pac interno com "png" e "bin".
 *
 * No PSP as imagens nao sao PNG: o conversor de assets vai trocar por texturas prontas.
 * Enquanto isso, PNG e decodificado em tempo de execucao (texture.c). */
#ifndef GAMEDATA_H
#define GAMEDATA_H
#include <stdint.h>
#include <stdbool.h>
#include "structs.h"

#define GAMEDATA_SOUND_MAX 20
#define GAMEDATA_TYPE_CNV 0
#define GAMEDATA_TYPE_ACT 1
#define GAMEDATA_TYPE_BIN 2
#define GAMEDATA_TYPE_DAC 3
#define GAMEDATA_TYPE_MAX 4
#define GAMEDATA_IMG_MAX 256

typedef struct SpriteData {
    int32_t imageCount;
    int32_t image[GAMEDATA_IMG_MAX];   /* ids de textura (gfx) */
    int8_t *pData;                     /* array Java (JLEN) */
} SpriteData;

typedef struct GameData {
    int8_t *data[GAMEDATA_TYPE_MAX];   /* arrays Java (JLEN) */
    int32_t iSoundCount;
    int32_t imageCount;
    int32_t image[GAMEDATA_IMG_MAX];
    int16_t *piGameData;
    int32_t *piGameDataPos, *piGameDataXSize, *piGameDataYSize;
    int8_t *sound[GAMEDATA_SOUND_MAX];
    SpriteData *sprite;
    char NAME[64];
} GameData;

void GameData_New(GameData *g);
/* PrivGameData.newGameDataInstance(): com GlobalH.isPriv = false devolve um GameData comum. */
GameData *PrivGameData_newGameDataInstance(void);
bool GameData_InitFile(GameData *g, GlobalWork *gw, const char *name, int cnvType, int loadFilter);
bool GameData_InitBytes(GameData *g, GlobalWork *gw, const uint8_t *src, int32_t len, int cnvType, int loadFilter);
void GameData_Dispose(GameData *g, GlobalWork *gw);
int32_t GameData_getSoundCount(GameData *g);
int8_t *GameData_getSoundData(GameData *g, int no);
int8_t *GameData_getData(GameData *g, int type);
SpriteData *GameData_getSprite(GameData *g);
int32_t GameData_getImage(GameData *g, int no);
int32_t GameData_getImageWidth(GameData *g, int no);
int32_t GameData_getImageHeight(GameData *g, int no);

bool SpriteData_Init(SpriteData *s, GlobalWork *gw, int32_t off, const uint8_t *src, int32_t len);
void SpriteData_Clear(SpriteData *s, GlobalWork *gw);
void SpriteData_Dispose(SpriteData *s, GlobalWork *gw);
int8_t *SpriteData_getData(SpriteData *s);
int32_t SpriteData_getImage(SpriteData *s, int no);
int32_t SpriteData_getImageWidth(SpriteData *s, int no);
int32_t SpriteData_getImageHeight(SpriteData *s, int no);

#endif
