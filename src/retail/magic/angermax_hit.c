//! PSYQ=3.3 CC1=2.6.3
#include "weapon_model.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    u8 color[4];
    s16 depthBias;
    s16 pad1A[3];
} MagicSlashEffect;

extern MagicSlashEffect g_BattleEffectSlots[];

// Scratchpad work area
typedef struct {
    SVECTOR pos;
    SVECTOR vector;
    MATRIX matrix;
} MagicHitWork;

extern MagicHitWork* g_MagicHitWork;
extern s32 g_MagicCaster;

void MagicDrawHit(void);
void MagicDrawFlash(void);
void MagicDrawSpark(void);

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
    for (i = 0; i < 15; i++) {
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
        effect->pos = g_MagicHitWork->pos;
        effect->color[0] = 255;
        effect->color[1] = rand();
        effect->color[2] = 0;
        effect->color[3] = 0x62; // semi-transparent TILE_1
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
