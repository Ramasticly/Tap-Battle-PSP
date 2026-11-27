/* stubs.h - classes Android/online sem equivalente no PSP (port offline).
 * Cada stub reproduz o comportamento do original quando nao ha conexao: assim o TCBManajer segue
 * pelos mesmos caminhos que segue num Android sem rede/Bluetooth.
 *
 *   BluetoothManajer ... nunca conecta (isConnect = false, sem dados)
 *   Downloader ......... os stubs Java originais (isDownload = true, sem dados)
 *   smapInit ........... os stubs Java originais (isEnd = true, getError = -1)
 *   glview ............. SmapStart/End, BluetoothStart (= usuario cancelou), startBrowser (log)
 *   NewsData, Logue .... ports diretos */
#ifndef STUBS_H
#define STUBS_H
#include <stdint.h>
#include <stdbool.h>
#include "structs.h"

/* ---- BluetoothManajer ---- */
typedef struct BluetoothManajer BluetoothManajer;
BluetoothManajer *BluetoothManajer_getInstance(void);
void BluetoothManajer_clearInstance(void);
void BluetoothManajer_start(BluetoothManajer *b);
void BluetoothManajer_reset(BluetoothManajer *b);
void BluetoothManajer_dispose(BluetoothManajer *b);
bool BluetoothManajer_isConnect(BluetoothManajer *b);
bool BluetoothManajer_isServer(BluetoothManajer *b);
void BluetoothManajer_ReadStop(BluetoothManajer *b);
void BluetoothManajer_setData(BluetoothManajer *b, const int8_t *data, int32_t size);
int8_t *BluetoothManajer_getSendData(BluetoothManajer *b);
int32_t BluetoothManajer_getReadDataSize(BluetoothManajer *b);
int8_t *BluetoothManajer_getData(BluetoothManajer *b);
void BluetoothManajer_clearData(BluetoothManajer *b);
/* utilitarios estaticos reais */
int32_t BluetoothManajer_readIntLE(const int8_t *b, int32_t off);
int32_t BluetoothManajer_readShortLE(const int8_t *b, int32_t off);
int32_t BluetoothManajer_u8(int8_t b);

/* ---- Downloader ---- */
typedef struct Downloader Downloader;
Downloader *Downloader_getInstance(void);
void Downloader_Clear(Downloader *d);
int8_t *Downloader_GetData(Downloader *d);      /* array Java vazio (estatico; nao liberar) */
int32_t Downloader_GetSize(Downloader *d);
void Downloader_SetAPI(Downloader *d, int32_t api);
bool Downloader_SetURL(Downloader *d, const char *url);
bool Downloader_isDownload(Downloader *d);

/* ---- smapInit ---- */
typedef struct smapInit { int unused; } smapInit;
bool smapInit_isEnd(smapInit *s);
int32_t smapInit_getError(smapInit *s);
void smapInit_Init(smapInit *s);
int32_t smapInit_getSize(smapInit *s, int32_t i);
int32_t smapInit_getDataVersion(smapInit *s, int32_t i, int32_t j);
const char *smapInit_getDataURL(smapInit *s, int32_t i, int32_t j);
int32_t smapInit_getDataNo(smapInit *s, int32_t i, int32_t j);

/* ---- AndroidGLView (metodos chamados pelo TCBManajer via gw.glview) ---- */
void GLView_SmapStart(GlobalWork *gw);
void GLView_SmapEnd(GlobalWork *gw);
void GLView_BluetoothStart(GlobalWork *gw);
void GLView_BluetoothEnd(GlobalWork *gw);
void GLView_startBrowser(GlobalWork *gw, const char *url);

/* ---- NewsData ---- */
typedef struct NewsData { char dl_url[256], start[32], end[32], web_url[256]; } NewsData;
void NewsData_New(NewsData *n, const char *csv);
bool NewsData_checkDate(const NewsData *n, int32_t i);
const char *NewsData_getDataURL(const NewsData *n);
const char *NewsData_getWebURL(const NewsData *n);

/* ---- Logue ---- */
extern bool Logue_deuerro;
void Logue_StackTrace(const char *what);
void Logue_texto(const char *s);

#endif
