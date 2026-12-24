//! PSYQ=3.3 CC1=2.6.3
#include "carel.h"
#include "effect_prims.h"

#define SPARK ((BattleSpriteDesc*)0x1F800000)

#define SPARK_FRAMES 30 // of a target

extern u8 g_MagicSparkColumns[9];
extern s16 g_MagicSparkCluts[5];

void MagicDrawSpark(void) {
    MagicSparkEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->size, -500);
    SPARK->x = SPARK->y = -16;
    SPARK->u = g_MagicSparkColumns[effect->frame];
    SPARK->v = effect->v;
    SPARK->h = SPARK->w = 31;
    *(u32*)&SPARK->r = FT4_GREY_TRANS;
    SPARK->tpage = effect->tpage;
    SPARK->clut = effect->clut;
    g_MagicPrimBuffer = BattleEffectSpriteAdd(SPARK, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= (effect->v == 0x80 ? 8 : 9)) { // the last row has one picture less
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Two sparks a frame on random parts of the target, all alike.
void MagicUpdateSparks(void) {
    MagicSparkEffect* effect = CURRENT_EFFECT;
    MagicSparkEffect* spark;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 2; i++) {
        effect->bone = (effect->bone + (rand() & 3) + 1) % g_BattleModels[effect->target].numBones;
        spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
        BattleGetPartPosition(effect->target, effect->bone, &spark->pos);
        spark->pos.vx += rand() % 500 - 250;
        spark->pos.vy += rand() % 500 - 250;
        spark->pos.vz += rand() % 500 - 250;
        spark->v = effect->v;
        spark->clut = effect->clut;
        spark->size = (rand() & 0xFFF) + 0x1000;
        spark->tpage = effect->tpage;
    }
    if (++effect->frame >= SPARK_FRAMES) {
        BattleQueueTargetImpact(effect->target);
        effect->startFrame = EFFECT_DONE;
    }
}

// The same in five colours and three shapes.
void MagicUpdateMixedSparks(void) {
    MagicSparkEffect* effect = CURRENT_EFFECT;
    MagicSparkEffect* spark;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 2; i++) {
        spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
        effect->bone = (effect->bone + (rand() & 3) + 1) % g_BattleModels[effect->target].numBones;
        BattleGetPartPosition(effect->target, effect->bone, &spark->pos);
        spark->pos.vx += rand() % 500 - 250;
        spark->pos.vy += rand() % 500 - 250;
        spark->pos.vz += rand() % 500 - 250;
        spark->v = rand() % 3 << 5;
        spark->clut = g_MagicSparkCluts[rand() % 5];
        spark->size = (rand() & 0xFFF) + 0x1000;
        spark->tpage = effect->tpage;
    }
    if (++effect->frame >= SPARK_FRAMES) {
        BattleQueueTargetImpact(effect->target);
        effect->startFrame = EFFECT_DONE;
    }
}

// The same in one colour and two shapes, for half the time.
void MagicUpdateTwoSparks(void) {
    MagicSparkEffect* effect = CURRENT_EFFECT;
    MagicSparkEffect* spark;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 2; i++) {
        spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
        effect->bone = (effect->bone + (rand() & 3) + 1) % g_BattleModels[effect->target].numBones;
        BattleGetPartPosition(effect->target, effect->bone, &spark->pos);
        spark->pos.vx += (rand() & 500) - 250;
        spark->pos.vy += (rand() & 500) - 250;
        spark->pos.vz += (rand() & 500) - 250;
        spark->v = (rand() & 1) * 0x60 + 0x20;
        spark->clut = SPARK_CLUT(2);
        spark->size = (rand() & 0xFFF) + 0x1000;
        spark->tpage = effect->tpage;
    }
    if (effect->frame++ >= SPARK_FRAMES / 2) {
        BattleQueueTargetImpact(effect->target);
        effect->startFrame = EFFECT_DONE;
    }
}
