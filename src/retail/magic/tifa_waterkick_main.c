//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define DRAW_CTX ((TifaDrawCtx*)0x1F800000)

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 scale;
    s16 scaleY;
    s16 speed;
    s16 length;
    s16 target;
    s16 pad16;
    s16 duration;
    s16 fadeStart;
    s16 pad1C[2];
} TifaKickEffect;

typedef struct {
    s16 active;
    s16 pad02[11];
} TifaParticle;

extern TifaKickEffect g_BattleEffectSlots[];
extern TifaParticle* g_MagicTexEnd; // the particles lie behind the texture
extern s32 g_MagicTargetMask;
extern SVECTOR g_MagicHitPos;
extern s32 g_MagicTrailIndex;
extern TifaRingBuf g_MagicTrails[8];

// Empties the next of the eight trails, which are used in turn.
static inline void TifaStartTrail(void) {
    g_MagicTrails[g_MagicTrailIndex].head = g_MagicTrails[g_MagicTrailIndex].tail =
        g_MagicTrails[g_MagicTrailIndex].count = 0;
    g_MagicTrails[g_MagicTrailIndex].capacity = 20;
    if (++g_MagicTrailIndex >= 8) {
        g_MagicTrailIndex = 0;
    }
}

// Waterkick: the kick with its trail, the hit and the sparks.
void MagicTifaWaterkick(void) {
    TifaKickEffect* effect;
    TifaKickEffect* spawned;
    TifaDrawCtx* ctx;
    s32 i;
    s32 count;
    s32 size;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    ctx = DRAW_CTX;
    if (effect->frame == 6) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHitBurstA)];
        spawned->pos = effect->pos;
        spawned->pos.vx += rand() % 100 - 50;
        spawned->pos.vy += rand() % 100 - 50;
        spawned->pos.vz += rand() % 100 - 50;
        i = 0x1400; // the size: only a variable that is set again later gives the original code
        count = rand() % 0x800 + 0x1100;
        spawned->scale = (i * count) >> 12;
        spawned->duration = 1;
        count = rand() % 4 + 6;
        for (i = 0; i < count; i++) {
            spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHitBurstB)];
            spawned->pos = effect->pos;
            spawned->pos.vx += rand() % 700 - 350;
            spawned->pos.vy += rand() % 700 - 350;
            spawned->pos.vz += rand() % 700 - 350;
            size = 0xDC0;
            spawned->scale = (size * (rand() % 0x500 + 0xA00)) >> 12;
            spawned->duration = 1;
        }
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x125);
    }
    if (effect->frame == 5) {
        ctx->center.vx = 0;
        ctx->center.vy = 200;
        ctx->center.vz = 0;
        MagicTransformPoint(&g_BattleModels[g_MagicCaster].boneTransforms[23].m, &ctx->center, &g_MagicHitPos);
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &effect->pos);
        effect->pos.vy = g_MagicHitPos.vy - 320;
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaKickSparks)];
        spawned->pos = effect->pos;
        spawned->scale = 50;
        spawned->scaleY = 270;
        spawned->speed = 3;
        spawned->length = 20;
        spawned->duration = 10;
        spawned->fadeStart = 6;
        for (i = 99; i >= 0; i--) {
            g_MagicTexEnd[i].active = 0;
        }
    }
    if (effect->frame == 6) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaFlashOrb)];
        spawned->pos = effect->pos;
        spawned->scale = spawned->scaleY = 0xB75;
        spawned->duration = 9;
        spawned->fadeStart = 5;
    }
    if (effect->frame == 8) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaFlashOrb)];
        spawned->pos = effect->pos;
        spawned->scale = spawned->scaleY = 0x898;
        spawned->duration = 7;
        spawned->fadeStart = 3;
    }
    if (effect->frame == 0) {
        spawned = &g_BattleEffectSlots[BattleEffectRegister(MagicTifaDrawKickTrail)];
        spawned->fadeStart = 7;
        spawned->duration = g_MagicTrailIndex;
        TifaStartTrail();
        TifaStartTrail();
        TifaStartTrail();
        BattleAkaoCommand(0x20, BattleEntityGetStereoPan(g_MagicTargetMask), 0xE7);
    }
    if (effect->frame == 6) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame >= 16) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
