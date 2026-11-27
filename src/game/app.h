/* app.h - casca do jogo: port de DragonballtapActivity.onCreate/onPause/onResume, AndroidGLView e
 * AndroidGLRender.onDrawFrame. */
#ifndef APP_H
#define APP_H
#include <stdbool.h>
#include "../platform/input.h"

/* onCreate: GlobalWork, idioma, Graphics2D, InitScreen, fonte e TCBManajer.Init. */
bool App_Create(void);
/* Um quadro (onDrawFrame): entrada -> TCBManajer.Run (logica + desenho) -> cursor. */
void App_Frame(const InputState *in);
/* true quando o jogo pediu para sair (bThreadActive = false -> Dispose + finish). */
bool App_Finished(void);
/* onPause / onResume (suspensao do PSP, menu HOME). */
void App_Pause(void);
void App_Resume(void);
void App_Destroy(void);

#endif
