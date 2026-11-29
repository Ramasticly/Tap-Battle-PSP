/* tcbm_glue.c - liga o TCBManajer traduzido (tcbm_gen.c) a casca do jogo (tcbm_iface.h).
 * Init/Run/Dispose/suspendBGM/resumeBGM ja tem a assinatura da interface no codigo gerado. */
#include "tcbm_gen.h"
#include "../tcbm_iface.h"
#include "../../platform/plat.h"
#include <stdio.h>

TCBManajer *TCBManajer_New(void) {
    static bool clinit_done;
    if (!clinit_done) {                 /* inicializadores estaticos rodam uma vez, antes do construtor */
        TCBManajer_clinit();
        clinit_done = true;
    }
    TCBManajer *tm = (TCBManajer *)calloc(1, sizeof(TCBManajer));
    if (tm) TCBManajer_ctor(tm);
    return tm;
}

Controller *TCBManajer_GetController(TCBManajer *tm) { return tm ? tm->controller : NULL; }

/* Retrato do estado para o log: flags de desenho e o md (estado) de cada tarefa ativa. */
int TCBManajer_DebugState(TCBManajer *tm) {
    char buf[512];
    int n = 0, k = 0;
    for (TCB *t = TCBM_tcbHead ? TCBM_tcbHead->next : NULL; t && k < 40 && n < (int)sizeof buf - 24; t = t->next, k++)
        n += snprintf(buf + n, sizeof buf - (size_t)n, " %d:%d", (int)t->prio, (int)t->md);
    buf[n] = 0;
    LOGI("tcbm", "bDrawSkip=%d bDrawLoading=%d iObjNum=%d tarefas(prio:md):%s", TCBM_bDrawSkip,
         TCBM_bDrawLoading, tm ? (int)tm->iObjNum : -1, buf);
    /* botoes virtuais ativos (para conferir o mapeamento dos botoes do PSP) */
    Controller *c = tm ? tm->controller : NULL;
    int nb = c ? Controller_GetCount(c) : 0;
    if (nb > 0) {
        n = 0;
        for (int i = 0; i < nb && n < (int)sizeof buf - 40; i++) {
            const ButtonObject *b = &c->gamePad.buttonObj[i];
            n += snprintf(buf + n, sizeof buf - (size_t)n, " [t%d %d,%d %dx%d]", (int)b->Type, (int)b->Pos[0],
                          (int)b->Pos[1], (int)b->Range[0], (int)b->Range[1]);
        }
        LOGI("tcbm", "botoes virtuais:%s", buf);
    }
    return TCBM_tcbHead && TCBM_tcbHead->next ? TCBM_tcbHead->next->md : -1;
}

