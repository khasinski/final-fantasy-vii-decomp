//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicBlastEffect;

extern MagicBlastEffect g_BattleEffectSlots[];
extern MATRIX g_MagicBurstBasis;
extern s16 g_MagicPuffAngle;
extern CVECTOR g_BattleStageFarColor;
extern u_long g_MagicTexture[];
extern void* g_BattlePrim;

void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* matrix);
void MagicDrawPuff(void);
void MagicDrawShell(void);
void MagicDrawCore(void);
void MagicDrawHit(void);
void MagicDrawBeam(void);
void MagicDrawBeamHead(void);
void MagicDrawBlast(void);
void MagicDrawBurst(void);

void MagicUpdateAttack(void) {
    MagicBlastEffect* effect = CURRENT_EFFECT;
    MagicBlastEffect* child;
    SVECTOR distance;
    SVECTOR offset;
    SVECTOR unused;
    s16 length;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 0 && effect->frame < 11 && effect->frame % 4 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShell)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCore)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->scale = 0;
    }
    if (effect->frame == 30) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        distance.vx = effect->velocity.vx - child->pos.vx;
        distance.vy = effect->velocity.vy - child->pos.vy;
        distance.vz = effect->velocity.vz - child->pos.vz;
        length = SquareRoot0(distance.vx * distance.vx + distance.vy * distance.vy + distance.vz * distance.vz);
        child->scale = length * 0x1200 / 3000;
        child->speed = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeamHead)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->scale = length;
        child->speed = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        g_BattlePrim = BattleAddScreenFlash(128, 128, 128);
    }
    if (effect->frame == 36) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
        g_BattleStageFarColor.b = g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.r = 32;
        BattleFixedPointRampUpdateInit(0x1000, 10);
    }
    if (effect->frame >= 51 && effect->frame < 66) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            g_MagicPuffAngle = effect->frame << 9;
            offset.vx = (rsin(g_MagicPuffAngle) * 800) >> 12;
            offset.vz = (rcos(g_MagicPuffAngle) * 800) >> 12;
            child->pos.vx = effect->velocity.vx + offset.vx;
            child->pos.vy = effect->velocity.vy + rand() % 800;
            child->pos.vz = effect->velocity.vz + offset.vz;
            child->velocity.vx = offset.vx >> 2;
            child->velocity.vz = offset.vz >> 2;
            child->kind = 0;
        }
    }
    if (effect->frame == 67) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHit)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
    }
    if (effect->frame == 72) {
        BattleQueueTargetImpact(effect->target);
        for (i = 0; i < 4; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            child->pos.vx = effect->velocity.vx;
            child->pos.vy = effect->velocity.vy;
            child->pos.vz = effect->velocity.vz;
            child->pos.vx += -600 + rand() % 1200;
            child->pos.vy += -600 + rand() % 1200;
            child->pos.vz += -600 + rand() % 1200;
            child->kind = 1;
        }
        BattlePlaySoundAtActor(0xFA, effect->target, 0x40);
    }
    if (++effect->frame == 80) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicBlastEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    SVECTOR direction;

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    direction.vx = effect->velocity.vx - effect->pos.vx;
    direction.vy = effect->velocity.vy - effect->pos.vy;
    direction.vz = effect->velocity.vz - effect->pos.vz;
    BattleMatrixFromDirection(&direction, &g_MagicBurstBasis);
    effect->target = target;
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x78, caster, 0x40);
}
