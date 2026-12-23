//! PSYQ=3.3 CC1=2.6.3
#include "almighty.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 target;
    s16 pad06;
    SVECTOR pos;
    SVECTOR rotation; // the way it flies
    s16 speed;
    s16 scale;
    s16 spin;
    s16 pad1E;
} MagicSparkleEffect;

#define SPARKLE_FRAMES 17
#define SPAWN_FRAMES 10 // a new ring of sparkles on each, then the target is hit

extern MagicSparkleEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicDirection;
extern u8 g_MagicSparkleColumns[];
extern BattleSpriteDesc g_MagicSparkle;

// It turns upwards as it slows down.
void MagicDrawSparkle(void) {
    SVECTOR* step = (SVECTOR*)0x1F800000;
    MATRIX* matrix = (MATRIX*)0x1F800008;
    MagicSparkleEffect* effect = CURRENT_EFFECT;

    g_MagicSparkle.u = g_MagicSparkleColumns[effect->frame];
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicSparkle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= SPARKLE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        step->vx = effect->speed;
        step->vy = 0;
        step->vz = 0;
        RotMatrixYXZ(&effect->rotation, matrix);
        ApplyMatrixSV(matrix, step, step);
        effect->pos.vx += step->vx >> 4;
        effect->pos.vy += step->vy >> 4;
        effect->pos.vz += step->vz >> 4;
        effect->speed -= effect->speed >> 3;
        effect->rotation.vz += (-0x400 - effect->rotation.vz) >> 2;
        effect->rotation.vx += effect->spin;
    }
}

void MagicUpdateSparkles(void) {
    MagicSparkleEffect* effect = CURRENT_EFFECT;
    MagicSparkleEffect* sparkle;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < SPAWN_FRAMES) {
        g_MagicDirection.vy = rand() & 0xFFF;
        for (i = 0; i < g_MagicSparkleCount; i++) {
            sparkle = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparkle)];
            sparkle->pos = effect->pos;
            sparkle->scale = rand() % 8192 + 0x1000;
            sparkle->rotation = g_MagicDirection;
            sparkle->speed = (rand() % 400 + 100) * 16;
            sparkle->spin = rand() % 100 - 50;
            g_MagicDirection.vy += 0x1000 / g_MagicSparkleCount;
        }
    } else {
        BattleQueueTargetImpact(effect->target);
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicSpawnSparkles(s32 target, s32 caster) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];

    effect->target = target;
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
    effect->pos.vy = 0;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x8B);
}
