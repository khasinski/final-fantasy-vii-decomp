//! PSYQ=3.3 CC1=2.6.3
#include "titan.h"

extern MagicPoints g_MagicRim;
extern MATRIX g_MagicRimMatrix;

#define RIM_MATRIX ((MATRIX*)0x1F800000)

// Thirty sparks around the rim of the hole.
void MagicBurst(void) {
    VECTOR* world = (VECTOR*)0x1F800020;
    long* flag = (long*)0x1F800030;
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MagicSpriteEffect* spark;
    s32* rim = &g_MagicRim.count;
    s32 count = *rim / 8;
    SVECTOR* points = (SVECTOR*)(rim + 1);
    s32 i;

    g_MagicRimMatrix.t[0] = effect->pos.vx;
    g_MagicRimMatrix.t[1] = effect->pos.vy;
    g_MagicRimMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_MagicView, &g_MagicRimMatrix, RIM_MATRIX);
    SetRotMatrix(RIM_MATRIX);
    SetTransMatrix(RIM_MATRIX);
    for (i = 0; i < 30; i++) {
        spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
        RotTrans(&points[rand() % count], world, flag);
        spark->pos.vx = world->vx;
        spark->pos.vy = world->vy;
        spark->pos.vz = world->vz;
        spark->scale = rand() % 4096 + 8192;
    }
    effect->startFrame = EFFECT_DONE;
}
