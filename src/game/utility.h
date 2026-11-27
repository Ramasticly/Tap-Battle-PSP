/* utility.h - port das partes de Utility.java usadas pelo jogo (arquivos e .pac crus).
 * Arrays devolvidos sao arrays Java (jrt.h: JNEW/JLEN/jarr_free); o chamador libera.
 *
 * Diferencas para o PSP:
 *   - "assets" = ms0:/PSP/GAME/TCB/assets (saida do conversor); "files" = .../data (gravavel).
 *   - Um nome terminado em ".png" e procurado primeiro como ".ptx" (o conversor troca as imagens
 *     soltas, ex. loading.png, por texturas prontas). Texture_loadEncoded aceita os dois formatos. */
#ifndef UTILITY_H
#define UTILITY_H
#include <stdint.h>
#include <stdbool.h>

/* readDataFile(context, name): "save.bin" vem da area gravavel (copiado dos assets na 1a vez);
 * qualquer outro nome vem dos assets. NULL se nao existir. */
int8_t *Utility_readDataFile(const char *name);
/* readDataFile(context, name, offset, size): sempre aloca 'size' bytes (como o Java). */
int8_t *Utility_readDataFilePart(const char *name, int32_t offset, int32_t size);
int8_t *Utility_readDataRaw(const char *name);
/* writeDataFile(context, name, w, bSDcard) */
bool Utility_writeDataFile(const char *name, const int8_t *w);
/* writeDataFile(name, w, dataOffset, dataLength, outOffset, bSDcard) */
bool Utility_writeDataFileAt(const char *name, const int8_t *w, int32_t dataOffset, int32_t dataLength, int32_t outOffset);
bool Utility_checkFile(const char *name);
bool Utility_deleteFile(const char *name);
/* InttoString(len, val): ultimos 'len' caracteres de "0000000000000000" + val (anel de buffers). */
const char *Utility_InttoString(int32_t len, int32_t val);

int8_t *Utility_getPackBinary(const int8_t *data, int32_t no);
int32_t Utility_getPackCount(const int8_t *data, int32_t offset);
int32_t Utility_getPackPos(const int8_t *data, int32_t no, int32_t offset);
int32_t Utility_getPackSize(const int8_t *data, int32_t no, int32_t offset);

#endif
