/* tcbm_rt.h - runtime do codigo gerado a partir do TCBManajer.java (tcbm_gen.c).
 * Junta os ports das outras classes e define a semantica do Java onde o C difere. */
#ifndef TCBM_RT_H
#define TCBM_RT_H
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../jrt.h"
#include "../jexc.h"
#include "../structs.h"
#include "../keydata.h"
#include "../controller.h"
#include "../gamedata.h"
#include "../graphics2d.h"
#include "../stringtexture.h"
#include "../soundeffect.h"
#include "../utility.h"
#include "../jstring.h"
#include "../stubs.h"
#include "../androidgltexture.h"

/* ------------------------------------------------------------------ acesso a array/objeto
 * JAT/JATN/JNN: sempre checados (usados dentro de try: lancam excecao como o Java).
 * JAX/JAXN/JNX: checados so com TCBM_CHECKED_ALL (depuracao no PC); no PSP viram acesso direto. */
/* As mensagens levam a linha do tcbm_gen.c; cada comando gerado tem a linha do Java em comentario. */
void jthrow_at(const char *what, int line) __attribute__((noreturn));
void jthrow_idx(int32_t i, int32_t len, int line) __attribute__((noreturn));
static inline int32_t jchk_idx(const void *a, int32_t i, int32_t len, int line) {
    if (!a) jthrow_at("NullPointerException (array)", line);
    if ((uint32_t)i >= (uint32_t)len) jthrow_idx(i, len, line);
    return i;
}
static inline void *jchk_nn(const void *p, int line) {
    if (!p) jthrow_at("NullPointerException", line);
    return (void *)p;
}
/* 'a' e 'i' sao avaliados UMA vez (statement expression do GCC): no Java, em
 * TaskMake(...)._work[0] = x a chamada acontece uma vez so. Uma macro que repetia 'a' chamava
 * _TaskMake tres vezes e criava tarefas fantasmas (bug visto na batalha, tarefa 936). */
#define JAT(a, i) (*({ __typeof__(&(a)[0]) _ja = (a); int32_t _ji = (i); \
                       &_ja[jchk_idx(_ja, _ji, JLEN(_ja), __LINE__)]; }))
#define JATN(a, i, n) (*({ __typeof__(&(a)[0]) _ja = (a); int32_t _ji = (i); \
                           &_ja[jchk_idx(_ja, _ji, (n), __LINE__)]; }))
#define JNN(p) ((__typeof__(p))jchk_nn((p), __LINE__))
#ifdef TCBM_CHECKED_ALL
#define JAX(a, i) JAT(a, i)
#define JAXN(a, i, n) JATN(a, i, n)
#define JNX(p) JNN(p)
#else
#define JAX(a, i) ((a)[i])
#define JAXN(a, i, n) ((a)[i])
#define JNX(p) (p)
#endif

/* ------------------------------------------------------------------ inteiros (semantica Java) */
static inline int32_t JDIV32(int32_t a, int32_t b) {
    if (b == 0) jthrow("ArithmeticException: / by zero");
    if (b == -1) return (int32_t)(0u - (uint32_t)a);      /* INT_MIN / -1 = INT_MIN */
    return a / b;
}
static inline int32_t JMOD32(int32_t a, int32_t b) {
    if (b == 0) jthrow("ArithmeticException: / by zero");
    if (b == -1) return 0;
    return a % b;
}
static inline int64_t JDIV64(int64_t a, int64_t b) {
    if (b == 0) jthrow("ArithmeticException: / by zero");
    if (b == -1) return (int64_t)(0ull - (uint64_t)a);
    return a / b;
}
static inline int64_t JMOD64(int64_t a, int64_t b) {
    if (b == 0) jthrow("ArithmeticException: / by zero");
    if (b == -1) return 0;
    return a % b;
}
#define JSHL32(a, b) ((int32_t)((uint32_t)(int32_t)(a) << ((b) & 31)))
#define JSHR32(a, b) ((int32_t)(a) >> ((b) & 31))
#define JUSHR32(a, b) ((int32_t)((uint32_t)(int32_t)(a) >> ((b) & 31)))
#define JSHL64(a, b) ((int64_t)((uint64_t)(int64_t)(a) << ((b) & 63)))
#define JSHR64(a, b) ((int64_t)(a) >> ((b) & 63))
#define JUSHR64(a, b) ((int64_t)((uint64_t)(int64_t)(a) >> ((b) & 63)))

/* float/double -> int/long como o Java: NaN -> 0, satura nos limites */
static inline int32_t JF2I(double v) {
    if (v != v) return 0;
    if (v >= 2147483647.0) return INT32_MAX;
    if (v <= -2147483648.0) return INT32_MIN;
    return (int32_t)v;
}
static inline int64_t JF2L(double v) {
    if (v != v) return 0;
    if (v >= 9223372036854775807.0) return INT64_MAX;
    if (v <= -9223372036854775808.0) return INT64_MIN;
    return (int64_t)v;
}

#define JMath_abs(x) ((x) < 0 ? -(x) : (x))
#define JMath_min(a, b) ((a) < (b) ? (a) : (b))
#define JMath_max(a, b) ((a) > (b) ? (a) : (b))

/* ------------------------------------------------------------------ arrays */
void *jarr_from(size_t elem, int32_t n, const void *src);          /* copia valores num array Java */
void *jarr_new2(size_t elem, int32_t a, int32_t b);                /* new T[a][b] */
void JArray_copy(const void *src, int32_t sp, void *dst, int32_t dp, int32_t n);   /* System.arraycopy */
/* readDataRaw lanca IOException quando o arquivo nao existe (no Java vem de getAssets().open) */
int8_t *JCHK_NULL_IO(int8_t *p);

/* ------------------------------------------------------------------ strings (UTF-8, imutaveis) */
const char *JStr_concat(const char *a, const char *b);
const char *JStr_fromLong(int64_t v);
const char *JStr_fromChar(uint16_t c);
const char *JStr_fromDouble(double v);
const char *JStr_valueOf(int64_t v);
int32_t JStr_length(const char *s);
bool JStr_equals(const char *a, const char *b);
bool JStr_startsWith(const char *s, const char *p);
const char **JStr_split(const char *s, const char *regex);
uint16_t *JStr_toCharArray(const char *s);
const char *JStr_trim(const char *s);
const char *JStr_substring(const char *s, int32_t a, int32_t b);
const char *JStr_fromBytesJ(const int8_t *b, const char *charset);
int32_t JInteger_parseInt(const char *s);

typedef struct JStrBuf { char *buf; size_t len, cap; } JStrBuf;
JStrBuf *JStrBuf_new(const char *init);
JStrBuf *JStrBuf_append(JStrBuf *b, const char *s);
const char *JStrBuf_toString(JStrBuf *b);

/* ------------------------------------------------------------------ objetos e stubs */
extern RectF JRectF_last;
RectF *JRectF_tmp(bool ok);                  /* resultado do drawString (null se falhou) */
float JRectF_width(const RectF *r);
float JRectF_height(const RectF *r);
StringTexture *StringTexture_alloc(void);
bool StringTexture_CreateBitmap(StringTexture *st, int32_t w, int32_t h);
AndroidGLTexture *AndroidGLTexture_alloc(void);
Controller *Controller_alloc(void);
offscreen *offscreen_alloc(void);
NewsData *NewsData_alloc(const char *csv);
TCB *TCB_alloc(void);
ObjReq *ObjReq_alloc(void);
const char **GlobalH_dataFolder(void);
int8_t *JStub_http2data(const char *url);
void JThread_sleep(int64_t ms);

#endif
