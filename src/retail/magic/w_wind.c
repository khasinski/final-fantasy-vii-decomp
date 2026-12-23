//! PSYQ=3.3 CC1=2.6.3
#include "w_wind.h"
#include "effect_prims.h"

extern SVECTOR g_MagicDirection;

// A sparkle that flies outwards; it turns upwards as it slows down.
void MagicDrawSparkle(void) {
    BattleSpriteDesc sprite = {-64, -64, 0, 0, 0x7F, 0x7F, 0x80, 0x80, 0x80, PRIM_POLY_FT4 | PRIM_TRANS, 0xAC, 0x3FF0};
    SVECTOR* step = (SVECTOR*)0x1F800000;
    MATRIX* matrix = (MATRIX*)0x1F800008;
    MagicSparkleEffect* effect = CURRENT_EFFECT;
    s32 frame;

    frame = effect->frame;
    if (frame < 13) {
        sprite.r = sprite.g = sprite.b = 0x80;
    } else {
        frame -= 13;
        if (frame < 4) {
            sprite.r = sprite.g = sprite.b = -(frame << 7) / 4 + 0x80;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&sprite, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        step->vx = effect->speed;
        step->vy = 0;
        step->vz = 0;
        RotMatrixYXZ(&effect->rotation, matrix);
        ApplyMatrixSV(matrix, step, step);
        effect->pos.vx += step->vx >> 4;
        effect->pos.vy += step->vy >> 4;
        effect->pos.vz += step->vz >> 4;
        effect->speed -= (effect->speed * 2) >> 4;
        effect->rotation.vz += ((-0x400 - effect->rotation.vz) * 2) >> 4;
        effect->rotation.vx += effect->spin;
    }
}

// Throws rings of sparkles for ten frames, then hits the targets.
void MagicUpdateSparkles(void) {
    MagicSparkleEffect* effect = CURRENT_EFFECT;
    MagicSparkleEffect* sparkle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < 10) {
        g_MagicDirection.vy = rand() & 0xFFF;
        for (i = 0; i < g_MagicSparkleCount; i++) {
            sparkle = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparkle)];
            sparkle->pos = effect->pos;
            sparkle->scale = rand() % 3072 + 0x400;
            sparkle->rotation = g_MagicDirection;
            sparkle->speed = (rand() % 600 + 200) * 16;
            sparkle->spin = rand() % 100 - 50;
            g_MagicDirection.vy += 0x1000 / g_MagicSparkleCount;
        }
    } else {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
