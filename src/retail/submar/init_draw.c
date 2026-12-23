//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"
#include "gte.h"

// Clears the screen, sets up the two buffers and the matrices of the light.
void SubInitDraw(void) {
    RECT rect;

    setRECT(&rect, 0, 0, 320, 480);
    ClearImage(&rect, 0, 0, 0);
    SetDefDispEnv(&g_SubDispEnvs[0], 0, 0, 320, 240);
    SetDefDrawEnv(&g_SubDrawEnvs[0], 0, 240, 320, 240);
    SetDefDispEnv(&g_SubDispEnvs[1], 0, 240, 320, 240);
    SetDefDrawEnv(&g_SubDrawEnvs[1], 0, 0, 320, 240);

#if defined(RETAIL_PAL) || defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_FR) || defined(RETAIL_PAL_ES) || \
    defined(RETAIL_PAL_ES_REV1)
    // The picture of 240 lines stands in the middle of the taller PAL screen.
    g_SubDispEnvs[0].screen.y = g_SubDispEnvs[1].screen.y = 24;
#endif
    g_SubDrawEnvs[1].ofs[0] = g_SubDrawEnvs[0].ofs[0] = 160;
    g_SubDrawEnvs[0].ofs[1] = 240 + 150;
    g_SubDrawEnvs[1].ofs[1] = 150;
    g_SubDrawEnvs[1].tpage = g_SubDrawEnvs[0].tpage = getTPage(0, 1, 512, 0);
    g_SubDrawEnvs[1].tw.w = g_SubDrawEnvs[0].tw.w = 255;
    g_SubDrawEnvs[1].tw.h = g_SubDrawEnvs[0].tw.h = 255;
    g_SubDrawEnvs[1].tw.x = g_SubDrawEnvs[0].tw.x = 0;
    g_SubDrawEnvs[1].tw.y = g_SubDrawEnvs[0].tw.y = 0;
    g_SubDrawEnvs[1].dtd = g_SubDrawEnvs[0].dtd = 0;
    g_SubDrawEnvs[1].isbg = g_SubDrawEnvs[0].isbg = 1;
    g_SubDrawEnvs[1].r0 = g_SubDrawEnvs[0].r0 = 0;
    g_SubDrawEnvs[1].g0 = g_SubDrawEnvs[0].g0 = 0;
    g_SubDrawEnvs[1].b0 = g_SubDrawEnvs[0].b0 = 0;

    srand(rand());
    g_SubUp.vx = g_SubAxisY.vx;
    g_SubUp.vy = g_SubAxisY.vy;
    g_SubUp.vz = g_SubAxisY.vz;

    gte_SetRotMatrix(&g_SubZeroMatrix);
    gte_SetTransMatrix(&g_SubZeroMatrix);
    gte_SetLightMatrix(&g_SubZeroMatrix);
    gte_ldbkdir(0, 0, 0);
    gte_SetColorMatrix(&g_SubZeroMatrix);
    gte_ldfcdir(0, 0, 0);
}
