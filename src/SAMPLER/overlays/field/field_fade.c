//! PSYQ=3.3 CC1=2.6.3

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"

void SysFadeInitPoly(void) {
    u16 tpage = GetTPage(0, 2, 0, 0);

    SetDrawMode(&g_FadePrims[0].mode, 0, 0, tpage, NULL);
    SetDrawMode(&g_FadePrims[1].mode, 0, 0, tpage, NULL);
    SetTile(&g_FadePrims[0].tile[0]);
    SetSemiTrans(&g_FadePrims[0].tile[0], 1);
    setRGB0(&g_FadePrims[0].tile[0], 0, 0, 0);
    setWH(&g_FadePrims[0].tile[0], 160, 224);
    SetTile(&g_FadePrims[1].tile[0]);
    SetSemiTrans(&g_FadePrims[1].tile[0], 1);
    setRGB0(&g_FadePrims[1].tile[0], 0, 0, 0);
    setWH(&g_FadePrims[1].tile[0], 160, 224);
    SetTile(&g_FadePrims[0].tile[1]);
    SetSemiTrans(&g_FadePrims[0].tile[1], 1);
    setRGB0(&g_FadePrims[0].tile[1], 0, 0, 0);
    setWH(&g_FadePrims[0].tile[1], 160, 224);
    SetTile(&g_FadePrims[1].tile[1]);
    SetSemiTrans(&g_FadePrims[1].tile[1], 1);
    setRGB0(&g_FadePrims[1].tile[1], 0, 0, 0);
    setWH(&g_FadePrims[1].tile[1], 160, 224);
}

static void SysFadeSetPolyMonochrome(void) {
    ClearOTagR(&g_FadeOT[g_RenderBufferIndex], 1);
    setXY0(&g_FadePrims[g_RenderBufferIndex].tile[0], 0, 0);
    setXY0(&g_FadePrims[g_RenderBufferIndex].tile[1], 160, 0);
    setRGB0(&g_FadePrims[g_RenderBufferIndex].tile[0], g_FadeLevel, g_FadeLevel, g_FadeLevel);
    setRGB0(&g_FadePrims[g_RenderBufferIndex].tile[1], g_FadeLevel, g_FadeLevel, g_FadeLevel);
    addPrim(&g_FadeOT[g_RenderBufferIndex], &g_FadePrims[g_RenderBufferIndex].tile[0]);
    addPrim(&g_FadeOT[g_RenderBufferIndex], &g_FadePrims[g_RenderBufferIndex].tile[1]);
    addPrim(&g_FadeOT[g_RenderBufferIndex], &g_FadePrims[g_RenderBufferIndex].mode);
}

// Darkens the picture that is on the screen a little more every frame.
static void SysFadeSetPolyFieldChange(void) {
    ClearOTagR(&g_FadeOT[g_RenderBufferIndex], 1);
    setXY0(&g_FadePrims[g_RenderBufferIndex].tile[0], 0, 0);
    setXY0(&g_FadePrims[g_RenderBufferIndex].tile[1], 160, 0);
    setRGB0(&g_FadePrims[g_RenderBufferIndex].tile[0], 8, 8, 8);
    setRGB0(&g_FadePrims[g_RenderBufferIndex].tile[1], 8, 8, 8);
    addPrim(&g_FadeOT[g_RenderBufferIndex], &g_FadePrims[g_RenderBufferIndex].tile[0]);
    addPrim(&g_FadeOT[g_RenderBufferIndex], &g_FadePrims[g_RenderBufferIndex].tile[1]);
    addPrim(&g_FadeOT[g_RenderBufferIndex], &g_FadePrims[g_RenderBufferIndex].mode);
}

// Runs one frame of the current field fade.
void SysFadeUpdate(void) {
    switch (g_FadeType) {
    case FFT_INSTANT:
        break;
    case FFT_INV4_TO_FIELD_SUB:
        g_FadeLevel -= 8;
        if (g_FadeLevel == 0 || g_FieldMovieJustStarted == 1) {
            g_FadeType = FFT_INSTANT;
        } else if (g_FadeLevel < 0) {
            g_FadeLevel = 128;
        }
        SysFadeSetPolyMonochrome();
        break;
    case FFT_FIELD_TO_INV4_SUB:
        g_FadeLevel += 4;
        if (g_FadeLevel == 128) {
            g_FadeType = FFT_INSTANT;
        } else if (g_FadeLevel > 128) {
            g_FadeLevel = 0;
        }
        SysFadeSetPolyMonochrome();
        break;
    case FFT_SYS_FADE_TO_BLACK_FIELD_CHANGE:
        g_FadeLevel += 4;
        if (g_FadeLevel == 128) {
            g_FadeType = FFT_INSTANT;
        } else if (g_FadeLevel > 128) {
            g_FadeLevel = 0;
        }
        SysFadeSetPolyFieldChange();
        break;
    case FFT_INSTANT_BLACK:
        break;
    }
}
