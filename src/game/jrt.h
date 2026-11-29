/* jrt.h - runtime minimo para o codigo vindo do Java.
 *
 * Arrays Java viram ponteiros C comuns (indexacao normal), com o comprimento guardado num
 * cabecalho logo antes do primeiro elemento: JLEN(p) equivale a p.length.
 * Diferente de um tradutor generico, aqui nao ha GC nem "TODO silencioso": quem aloca libera
 * (jarr_free), e o que nao tem equivalente deve falhar na compilacao. */
#ifndef JRT_H
#define JRT_H
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int32_t len; int32_t pad[3]; } JArrHdr;   /* 16 bytes: mantem alinhamento */

static inline void *jarr_new(size_t elem, int32_t n) {
    if (n < 0) n = 0;
    JArrHdr *h = (JArrHdr *)calloc(1, sizeof(JArrHdr) + (size_t)(n ? n : 1) * elem);
    if (!h) return NULL;
    h->len = n;
    return h + 1;
}
static inline void jarr_free(void *p) { if (p) free((JArrHdr *)p - 1); }
#define JNEW(T, n) ((T *)jarr_new(sizeof(T), (int32_t)(n)))
/* Funcao (nao macro): o argumento pode ter efeito colateral (ex.: JLEN(GetData())) e deve ser
 * avaliado uma vez so, como no Java. */
static inline int32_t jarr_len(const void *p) { return p ? ((const JArrHdr *)p)[-1].len : 0; }
#define JLEN(p) jarr_len(p)
/* Libera e zera (equivale a "x = null" quando x era o unico dono). */
#define JFREE(p) do { jarr_free(p); (p) = NULL; } while (0)

/* System.arraycopy */
#define JCOPY(src, sp, dst, dp, n) memmove((dst) + (dp), (src) + (sp), (size_t)(n) * sizeof *(dst))

/* Leitura little-endian (padrao de todos os formatos .pac). */
static inline int32_t rd_u16(const uint8_t *p) { return p[0] | p[1] << 8; }
static inline int32_t rd_s32(const uint8_t *p) {
    return (int32_t)((uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24);
}

#endif
