/* tcbm_glue.c - liga o TCBManajer traduzido (tcbm_gen.c) a casca do jogo (tcbm_iface.h).
 * Init/Run/Dispose/suspendBGM/resumeBGM ja tem a assinatura da interface no codigo gerado. */
#include "tcbm_gen.h"
#include "../tcbm_iface.h"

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

int TCBManajer_DebugState(TCBManajer *tm) {
    (void)tm;
    return TCBM_tcbNow ? TCBM_tcbNow->md : -1;
}
