//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR targetPos;
    s16 scale;
    s16 index;
    s16 target;
    s16 pad1A;
    s16 length;
    s16 pad1E;
} MagicSightEffect;

extern MagicSightEffect g_BattleEffectSlots[];
extern CVECTOR g_BattleStageFarColor;
extern MATRIX g_MagicBeamBasis;
extern SVECTOR g_MagicDirection;
extern u_long g_MagicTexture[];

void BattleFixedPointRampUpdateInit(s32 level, s32 frames);
void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* matrix);
s32 MagicDrawSight(void);

// Two pairs of beams swing about the line to the target.
void MagicUpdateSight(void) {
    MagicSightEffect* effect = CURRENT_EFFECT;
    MagicSightEffect* beam;
    SVECTOR unused[6];
    s16 length;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicDirection.vx = effect->targetPos.vx - effect->pos.vx;
        g_MagicDirection.vy = effect->targetPos.vy - effect->pos.vy;
        g_MagicDirection.vz = effect->targetPos.vz - effect->pos.vz;
        length = SquareRoot0(g_MagicDirection.vx * g_MagicDirection.vx + g_MagicDirection.vy * g_MagicDirection.vy +
                             g_MagicDirection.vz * g_MagicDirection.vz);
        for (i = 0; i < 4; i++) {
            beam = &g_BattleEffectSlots[BattleEffectRegister((void (*)(void))MagicDrawSight)];
            beam->pos.vx = effect->pos.vx;
            beam->pos.vy = effect->pos.vy;
            beam->pos.vz = effect->pos.vz;
            beam->targetPos.vy = ratan2(effect->targetPos.vx - effect->pos.vx, effect->targetPos.vz - effect->pos.vz);
            beam->index = i;
            beam->length = length;
            beam->scale = length * 0x1500 / 2800;
        }
    }
    if (effect->frame == 16) {
        BattleQueueTargetImpact(effect->target);
    }
    if (++effect->frame == 40) {
        effect->startFrame = EFFECT_DONE;
        BattleFixedPointRampUpdateInit(0, 10);
    }
}

void MagicSpawnSight(s32 target, s32 caster) {
    SVECTOR direction;
    MagicSightEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSight)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->targetPos);
    direction.vx = effect->targetPos.vx - effect->pos.vx;
    direction.vy = effect->targetPos.vy - effect->pos.vy;
    direction.vz = effect->targetPos.vz - effect->pos.vz;
    BattleMatrixFromDirection(&direction, &g_MagicBeamBasis);
    effect->target = target;
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnSight);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0x400, 10);
    BattlePlaySoundAtActor(0x62, caster, 0x40);
}
