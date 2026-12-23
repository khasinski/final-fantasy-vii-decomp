//! PSYQ=3.3 CC1=2.6.3
#include "jet.h"

#define DROP_FRAMES 10

void MagicDrawSplash(void) {
    MagicJetEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->picture == 0 ? 0x1800 : 0x2000, 0);
    g_MagicSplash.frameIndex = effect->frame;
    g_MagicSplash.color.r = g_MagicSplash.color.g = g_MagicSplash.color.b = 0x60;
    g_MagicSplash.frames = g_MagicSplashFrames[effect->picture];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSplash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicSplashFrames[effect->picture]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

#ifndef RETAIL_JP
// A point of light that slows down.
void MagicDrawDrop(void) {
    MagicJetEffect* effect = CURRENT_EFFECT;
    TILE_1* drop;
    long p;
    long flag;
    s32 depth;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    drop = g_MagicPrimBuffer;
    SetTile1(drop);
    drop->code = 0x6A; // TILE_1, semi-transparent
    depth = RotTransPers(&effect->pos, (long*)&drop->x0, &p, &flag);
    if (depth > 0) {
        drop->r0 = drop->g0 = drop->b0 = 0x80;
        AddPrim(&g_cDb->ot[depth >> 2], drop);
        g_MagicPrimBuffer = drop + 1;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx -= effect->velocity.vx / 4;
        effect->velocity.vy -= effect->velocity.vy / 4;
        effect->velocity.vz -= effect->velocity.vz / 4;
        if (++effect->frame == DROP_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
#endif
