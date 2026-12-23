//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

#ifndef SHOCKWAVE_FRAMES
#define SHOCKWAVE_FRAMES 30
#endif

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    u8 pad[20];
} MagicShockwaveEffect;

extern MagicShockwaveEffect g_BattleEffectSlots[];
extern VECTOR g_MagicShockwaveScale;
extern ModelRenderDesc g_MagicShockwave;

// A ring on the ground that turns, widens and fades.
void MagicDrawShockwave(void) {
    SVECTOR rotation;
    MATRIX view;
    MATRIX world;
    MagicShockwaveEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    rotation.vx = 0;
    rotation.vy = effect->frame << 6;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &world);
    g_MagicShockwaveScale.vx = g_MagicShockwaveScale.vz = effect->frame * 256 + 0x3000;
    g_MagicShockwaveScale.vy = effect->frame * 256 + 0x2000;
    ScaleMatrix(&world, &g_MagicShockwaveScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicShockwave.color = 0x80 - effect->frame * 4;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShockwave, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == SHOCKWAVE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
