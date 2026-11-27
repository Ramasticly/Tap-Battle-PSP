/* pgf.h - leitor de fontes PGF (formato das fontes do firmware do PSP, ex. flash0:/font/jpn0.pgf).
 * Implementacao propria, feita a partir da descricao do formato; decodifica os glifos na CPU
 * (bitmap de 4 bits de cobertura) para o StringTexture desenhar no buffer RGBA. */
#ifndef PGF_H
#define PGF_H
#include <stdint.h>
#include <stdbool.h>

typedef struct PgfFont PgfFont;

typedef struct PgfGlyph {
    int w, h;            /* tamanho do bitmap em pixels */
    int left, top;       /* posicao do bitmap: left a partir da caneta, top acima da linha de base */
    int advance64;       /* avanco horizontal em 1/64 de pixel */
    uint8_t *alpha;      /* w*h valores 0..15 (linha a linha); alocado por pgf_glyph, liberar com free */
} PgfGlyph;

/* Carrega a fonte inteira na memoria. NULL em falha. */
PgfFont *pgf_load(const char *path);
PgfFont *pgf_load_mem(uint8_t *data, int32_t size);   /* assume posse de data (malloc) */
void pgf_free(PgfFont *f);

/* Tamanho do "em" da fonte em pixels (hSize em pontos x resolucao / 72). */
float pgf_em_px(const PgfFont *f);

/* Decodifica o glifo de um codigo Unicode. false se nao existir. */
bool pgf_glyph(const PgfFont *f, uint32_t codepoint, PgfGlyph *out);

#endif
