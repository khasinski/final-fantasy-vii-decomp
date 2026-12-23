//! PSYQ=3.3 CC1=2.6.3
#include "titan.h"

extern SpriteRenderDesc g_MagicSpark;
extern SpriteAnim g_MagicSparkFrames;

void MagicDrawSpark(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, -128);
    g_MagicSpark.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= (u8)g_MagicSparkFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Five sparks in a ring around the middle of the pit.
void MagicAddSparks(void) {
    VECTOR* world = (VECTOR*)0x1F800300;
    long* flag = (long*)0x1F800310;
    SVECTOR* pos = (SVECTOR*)0x1F800314;
    MagicSpriteEffect* spark;
    s32 radius;
    s32 angle;
    s32 i;

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    pos->vy = 0;
    for (i = 0; i < 5; i++) {
        spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
        radius = rand() % 1500 + 500;
        angle = rand() & 0xFFF;
        pos->vx = radius * rsin(angle) >> 12;
        pos->vz = radius * rcos(angle) >> 12;
        RotTrans(pos, world, flag);
        spark->pos.vx = world->vx;
        spark->pos.vy = world->vy;
        spark->pos.vz = world->vz;
        spark->scale = rand() % 20480 + 12288;
    }
}
