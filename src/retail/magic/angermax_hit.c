//! PSYQ=3.3 CC1=2.6.3
#include "angermax.h"
#include "weapon_model.h"
#include "effect_prims.h"

#define SPARKS 15

void MagicDrawHit(void);
void MagicDrawFlash(void);

// A flash somewhere on the target, and sparks that fly the way the caster is facing.
void MagicSpawnHit(s32 target) {
    MagicSlashEffect* effect;
    s32 radius;
    s32 half;
    s32 offset;
    s32 i;

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &g_MagicHitWork->pos);
    radius = g_BattleModels[target].collisionRadius;
    offset = rand();
    half = radius / 2;
    g_MagicHitWork->pos.vx += offset % (half * 2) - half;
    g_MagicHitWork->pos.vy += rand() % (half * 2) - half;
    g_MagicHitWork->pos.vz += rand() % (half * 2) - half;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHit)];
    effect->pos = g_MagicHitWork->pos;
    effect->depthBias = -radius;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
    effect->pos = g_MagicHitWork->pos;
    effect->depthBias = -radius;
    for (i = 0; i < SPARKS; i++) {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
        effect->pos = g_MagicHitWork->pos;
        effect->color.r = 255;
        effect->color.g = rand();
        effect->color.b = 0;
        effect->color.cd = PRIM_TILE | PRIM_TRANS;
        g_MagicHitWork->vector.vx = rand() & 0xFFF;
        g_MagicHitWork->vector.vy = g_BattleModels[g_MagicCaster].rootRot.vy - 0x400;
        g_MagicHitWork->vector.vz = rand() % 256 + 0x300;
        RotMatrixYXZ(&g_MagicHitWork->vector, &g_MagicHitWork->matrix);
        g_MagicHitWork->vector.vx = rand() % 200 + 300;
        g_MagicHitWork->vector.vy = 0;
        g_MagicHitWork->vector.vz = 0;
        ApplyMatrixSV(&g_MagicHitWork->matrix, &g_MagicHitWork->vector, &effect->velocity);
    }
}
