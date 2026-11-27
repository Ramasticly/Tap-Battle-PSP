/* glrender.h - port de AndroidGLRender.java (InitScreen e controle do quadro). */
#ifndef GLRENDER_H
#define GLRENDER_H
#include "structs.h"

/* InitScreen(gl, width, height): calcula a escala logica (altura fixa 320) e monta a projecao.
 * No PSP: 480x272 -> largura logica 564, escala 0,85. */
void GLRender_InitScreen(GlobalWork *gw, int width, int height);

#endif
