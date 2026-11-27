/* jexc.h - excecoes do Java para o codigo traduzido (setjmp/longjmp).
 *
 *   JTRY_BEGIN(t) ... JTRY_CATCH(t) ... JTRY_END(t)
 *
 * Saidas do bloco try por break/continue/return/goto fazem JTRY_POP(t) antes (o tradutor gera).
 * jthrow() sem nenhum try ativo registra no log e encerra (no Java, a excecao chegaria ao catch do
 * TCBManajer.Run, que tambem para o jogo via Logue.deuerro).
 * Observacao: variaveis locais alteradas dentro do try e lidas no catch tem valor indefinido depois
 * do longjmp (nao sao volatile); os catch do TCBManajer so desviam o fluxo, nao leem locais. */
#ifndef JEXC_H
#define JEXC_H
#include <setjmp.h>

typedef struct JTry {
    jmp_buf jb;
    struct JTry *prev;
} JTry;

extern JTry *j_try_top;
extern const char *j_exc_what;     /* motivo da ultima excecao (para o log) */

void jthrow(const char *what) __attribute__((noreturn));

#define JTRY_BEGIN(t) { JTry t; t.prev = j_try_top; j_try_top = &t; if (setjmp(t.jb) == 0) {
#define JTRY_CATCH(t) j_try_top = t.prev; } else { j_try_top = t.prev;
#define JTRY_END(t) } }
#define JTRY_POP(t) (j_try_top = t.prev)

#endif
