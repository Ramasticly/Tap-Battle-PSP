/* glrender.c - port de AndroidGLRender.InitScreen. */
#include "glrender.h"
#include "../platform/gfx.h"

void GLRender_InitScreen(GlobalWork *gw, int width, int height) {
    gw->iScreenBaseWidth = width;
    gw->iScreenBaseHeight = height;
    gw->fScreenScale = 320.0f / (float)height;
    gw->iScreenScalWidth = (int)(width * gw->fScreenScale);
    gw->iScreenScalHeight = 320;
    gw->iScreenScalWidthMax = 568;
    gw->iFrameScalWidth = 0;
    gw->iFrameScalHeight = 0;
    gw->fScreenGameScale = (float)gw->iScreenScalWidth / 480.0f;

    gfx_projection_ortho(-(gw->iScreenScalWidth / 2.0f), gw->iScreenScalWidth / 2.0f,
                         -(gw->iScreenScalHeight / 2.0f), gw->iScreenScalHeight / 2.0f,
                         -100.0f, 100.0f);
    gw->iScreenOffsetX = (gw->iScreenScalWidth - 480) / 2;
    gw->iScreenDrawOffsetX = -((gw->iScreenScalWidth / 2) - gw->iScreenOffsetX);
    gw->iScreenDrawOffsetY = -(gw->iScreenScalHeight / 2);
    gfx_modelview_identity();
    gfx_blend(GFX_SRC_ALPHA, GFX_ONE_MINUS_SRC_ALPHA);
}
