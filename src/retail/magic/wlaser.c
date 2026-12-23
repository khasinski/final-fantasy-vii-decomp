//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR to;
    s16 pad14;
    s16 index;
    s16 pad18[2];
    s16 target;
    s16 caster;
} MagicLaserEffect;

extern MagicLaserEffect g_BattleEffectSlots[];
extern MagicLaserEffect g_BattleDetachedSlots[];
extern s32 g_MagicBeamLength; // number of pictures
extern SpriteRenderDesc g_MagicBeam;
extern SVECTOR g_MagicBeamRotation;
extern void* g_BattlePrim;
extern u_long g_MagicTexture[];

s32 BattleDetachedRegister(void (*callback)(void));
void MagicDrawSequence(void);
void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* matrix);
void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

void MagicDrawBeam(void) {
    MagicLaserEffect* effect = CURRENT_EFFECT;
    MATRIX facing;
    MATRIX matrix;
    MATRIX view;
    SVECTOR direction;
    VECTOR scale;
    s32 length;

    direction.vx = effect->to.vx - effect->pos.vx;
    direction.vy = effect->to.vy - effect->pos.vy;
    direction.vz = effect->to.vz - effect->pos.vz;
    length = SquareRoot0(direction.vx * direction.vx + direction.vy * direction.vy + direction.vz * direction.vz);
    BattleMatrixFromDirection(&direction, &facing);
    RotMatrix(&g_MagicBeamRotation, &matrix);
    MulMatrix0(&facing, &matrix, &matrix);
    scale.vx = (s16)length * 4096 / 2000;
    scale.vy = scale.vz = 0x4000;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicBeam.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicBeam, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == g_MagicBeamLength) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Both guns fire, then the target is covered with explosions.
void MagicUpdateLaser(void) {
    MagicLaserEffect* effect = CURRENT_EFFECT;
    MagicLaserEffect* child;
    s16 i;
    MATRIX unused;
    VECTOR unused2;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        for (i = 6; i < 8; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
            BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[i], &child->pos);
            child->to.vx = effect->to.vx;
            child->to.vy = effect->to.vy;
            child->to.vz = effect->to.vz;
        }
    }
    if (effect->frame >= 4 && effect->frame < 8) {
        child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSequence)];
        child->pos.vx = effect->to.vx + rand() % 800 - 400;
        child->pos.vy = effect->to.vy + rand() % 800 - 400;
        child->pos.vz = effect->to.vz + rand() % 800 - 400;
        child->index = 0;
    }
    if (effect->frame >= 8 && effect->frame < 16) {
        child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSequence)];
        child->pos.vx = effect->to.vx + rand() % 1200 - 600;
        child->pos.vy = effect->to.vy + rand() % 1200 - 600;
        child->pos.vz = effect->to.vz + rand() % 1200 - 600;
        child->index = 1;
        child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawSequence)];
        child->pos.vx = effect->to.vx + rand() % 1200 - 600;
        child->pos.vy = effect->to.vy + rand() % 1200 - 600;
        child->pos.vz = effect->to.vz + rand() % 1200 - 600;
        child->index = 2;
    }
    if (effect->frame == 10) {
        BattleQueueTargetImpact(effect->target);
        BattlePlaySoundAtActor(0xFA, effect->target, 0);
    }
    if (++effect->frame == 35) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicSpawnLaser(s32 target, s32 caster) {
    MagicLaserEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateLaser)];

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->to);
    effect->target = target;
    effect->caster = caster;
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnLaser);
    BattlePlaySoundAtActor(0x3A, caster, 0);
}
