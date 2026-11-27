/* jstring.h - strings vindas do Java. Internamente o port usa UTF-8 (const char *).
 *
 * JStr_fromBytes equivale a new String(bytes, off, len, charset) do Java, com o mesmo resultado:
 *   - "Shift_JIS": tabela gerada do charset do proprio Java (tools/sjis/GenSjisTable.java);
 *   - "utf-8" / "UTF-8": bytes invalidos viram U+FFFD pela regra de "maior subparte" (a do Java).
 * Outro charset: erro explicito (log + NULL), sem conversao silenciosa. */
#ifndef JSTRING_H
#define JSTRING_H
#include <stdint.h>

/* Devolve UTF-8 alocado com malloc (o chamador libera) ou NULL. */
char *JStr_fromBytes(const int8_t *b, int32_t off, int32_t len, const char *charset);

#endif
