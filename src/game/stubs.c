/* stubs.c - ver stubs.h. */
#include "stubs.h"
#include "jrt.h"
#include "../platform/plat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------- BluetoothManajer ---------------- */

struct BluetoothManajer { int unused; };
static BluetoothManajer *g_bt;

BluetoothManajer *BluetoothManajer_getInstance(void) {
    if (!g_bt) g_bt = (BluetoothManajer *)calloc(1, sizeof *g_bt);
    return g_bt;
}
void BluetoothManajer_clearInstance(void) { free(g_bt); g_bt = NULL; }
void BluetoothManajer_start(BluetoothManajer *b) { (void)b; }
void BluetoothManajer_reset(BluetoothManajer *b) { (void)b; }
void BluetoothManajer_dispose(BluetoothManajer *b) { (void)b; }
bool BluetoothManajer_isConnect(BluetoothManajer *b) { (void)b; return false; }
bool BluetoothManajer_isServer(BluetoothManajer *b) { (void)b; return false; }
void BluetoothManajer_ReadStop(BluetoothManajer *b) { (void)b; }
void BluetoothManajer_setData(BluetoothManajer *b, const int8_t *data, int32_t size) { (void)b; (void)data; (void)size; }
static int8_t *empty_jarr(void) {
    static int8_t *e;
    if (!e) e = JNEW(int8_t, 0);
    return e;
}
int8_t *BluetoothManajer_getSendData(BluetoothManajer *b) { (void)b; return empty_jarr(); }
int32_t BluetoothManajer_getReadDataSize(BluetoothManajer *b) { (void)b; return 0; }
int8_t *BluetoothManajer_getData(BluetoothManajer *b) { (void)b; return empty_jarr(); }
void BluetoothManajer_clearData(BluetoothManajer *b) { (void)b; }

int32_t BluetoothManajer_readIntLE(const int8_t *b, int32_t off) {
    return (b[off] & 0xFF) | ((b[off + 1] & 0xFF) << 8) | ((b[off + 2] & 0xFF) << 16) | ((int32_t)(b[off + 3] & 0xFF) << 24);
}
int32_t BluetoothManajer_readShortLE(const int8_t *b, int32_t off) { return (b[off] & 0xFF) | ((b[off + 1] & 0xFF) << 8); }
int32_t BluetoothManajer_u8(int8_t b) { return b & 0xFF; }

/* ---------------- Downloader ---------------- */

struct Downloader { int unused; };
Downloader *Downloader_getInstance(void) {
    static Downloader d;
    return &d;
}
void Downloader_Clear(Downloader *d) { (void)d; }
int8_t *Downloader_GetData(Downloader *d) { (void)d; return empty_jarr(); }
int32_t Downloader_GetSize(Downloader *d) { (void)d; return 0; }
void Downloader_SetAPI(Downloader *d, int32_t api) { (void)d; (void)api; }
bool Downloader_SetURL(Downloader *d, const char *url) { (void)d; (void)url; return false; }
bool Downloader_isDownload(Downloader *d) { (void)d; return true; }

/* ---------------- smapInit ---------------- */

bool smapInit_isEnd(smapInit *s) { (void)s; return true; }
int32_t smapInit_getError(smapInit *s) { (void)s; return -1; }
void smapInit_Init(smapInit *s) { (void)s; }
int32_t smapInit_getSize(smapInit *s, int32_t i) { (void)s; (void)i; return 0; }
int32_t smapInit_getDataVersion(smapInit *s, int32_t i, int32_t j) { (void)s; (void)i; (void)j; return -1; }
const char *smapInit_getDataURL(smapInit *s, int32_t i, int32_t j) { (void)s; (void)i; (void)j; return ""; }
int32_t smapInit_getDataNo(smapInit *s, int32_t i, int32_t j) { (void)s; (void)i; (void)j; return -1; }

/* ---------------- AndroidGLView ---------------- */

void GLView_SmapStart(GlobalWork *gw) { gw->iSmapEnd = 1; }
void GLView_SmapEnd(GlobalWork *gw) { gw->iSmapEnd = 1; gw->bRenderStop = false; }

/* No Android abre a tela de busca Bluetooth e o resultado volta em onActivityResult; sem Bluetooth,
 * o resultado e o de "cancelado": iBluetoothOK = -1 e a renderizacao continua. */
void GLView_BluetoothStart(GlobalWork *gw) {
    gw->iBluetoothOK = -1;
    BluetoothManajer_dispose(BluetoothManajer_getInstance());
    BluetoothManajer_clearInstance();
    gw->bRenderStop = false;
}
void GLView_BluetoothEnd(GlobalWork *gw) {
    (void)gw;
    BluetoothManajer_dispose(BluetoothManajer_getInstance());
    BluetoothManajer_clearInstance();
}
void GLView_startBrowser(GlobalWork *gw, const char *url) {
    (void)gw;
    LOGI("GLView", "startBrowser ignorado no PSP: %s", url ? url : "");
}

/* ---------------- NewsData ---------------- */

/* Campo i de uma lista separada por virgulas (como String.split(",")). */
static void field(const char *csv, int idx, char *out, size_t n) {
    out[0] = 0;
    for (int i = 0; i < idx && csv; i++) { csv = strchr(csv, ','); if (csv) csv++; }
    if (!csv) return;
    size_t k = 0;
    while (csv[k] && csv[k] != ',' && k + 1 < n) { out[k] = csv[k]; k++; }
    out[k] = 0;
}

void NewsData_New(NewsData *n, const char *csv) {
    field(csv, 0, n->dl_url, sizeof n->dl_url);
    field(csv, 1, n->start, sizeof n->start);
    field(csv, 2, n->end, sizeof n->end);
    field(csv, 3, n->web_url, sizeof n->web_url);
}

/* "yyyy/MM/dd" -> numero comparavel; -1 se nao reconhecer (no Java o parse falha e a string fica ""). */
static long parse_date(const char *s) {
    int y, m, d;
    if (sscanf(s, "%d/%d/%d", &y, &m, &d) != 3) return -1;
    return (long)y * 10000 + m * 100 + d;
}

bool NewsData_checkDate(const NewsData *n, int32_t i) {
    (void)i;
    if (n->start[0] == 0 || n->start[0] == '0') return true;
    int y, m, d;
    plat_date(&y, &m, &d);
    long now = (long)y * 10000 + m * 100 + d;
    long st = parse_date(n->start), en = strlen(n->end) > 1 ? parse_date(n->end) : -1;
    if (st >= 0 && now < st) return false;      /* str.compareTo(str2) < 0 */
    return en < 0 || now <= en;
}

const char *NewsData_getDataURL(const NewsData *n) { return n->dl_url; }
const char *NewsData_getWebURL(const NewsData *n) { return n->web_url; }

/* ---------------- Logue ---------------- */

bool Logue_deuerro = false;

void Logue_texto(const char *s) { LOGI("Logue", "%s", s ? s : ""); }

/* No Android grava o stack trace e mostra um dialogo "Erro fatal"; o laco de render para de chamar
 * Run enquanto deuerro for true. */
const char *j_exc_what __attribute__((weak));
void Logue_StackTrace(const char *what) {
    Logue_deuerro = true;
    Logue_texto(what);
    if (j_exc_what) Logue_texto(j_exc_what);    /* motivo da excecao (jexc.h) */
}
