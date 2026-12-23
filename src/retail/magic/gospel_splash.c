//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

extern MATRIX g_MagicSplashPlace;
extern MATRIX* g_MagicSplashMatrix;
extern SpriteRenderDesc g_MagicSplash;
extern SpriteAnim g_MagicSplashFrames;

void MagicDrawSplash(MagicParticle* splash) {
    g_MagicSplashPlace.t[0] = splash->pos.vx;
    g_MagicSplashPlace.t[2] = splash->pos.vz;
    CompMatrix(&g_MagicView, &g_MagicSplashPlace, g_MagicSplashMatrix);
    SetRotMatrix(g_MagicSplashMatrix);
    SetTransMatrix(g_MagicSplashMatrix);
    g_MagicSplash.frameIndex = splash->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSplash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        splash->frame++;
        if (splash->frame >= (u8)g_MagicSplashFrames.frameCount) {
            splash->startFrame = EFFECT_DONE;
        }
    }
}
