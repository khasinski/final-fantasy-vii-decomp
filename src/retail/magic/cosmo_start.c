//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 caster;
} MagicCosmoEffect;

extern MagicCosmoEffect g_BattleEffectSlots[];
extern s16 g_MagicTargets;
extern SVECTOR g_MagicTargetCenter;
extern MATRIX g_MagicBurstBasis;
extern CVECTOR g_BattleStageFarColor;
extern u8 g_BattleMenuLocked;
extern u_long g_MagicTexture[];

void BattleMatrixFromDirection(SVECTOR* direction, MATRIX* matrix);
void MagicDrawFlash(void);
void MagicDrawSphere(void);
void MagicDrawBeam(void);
void MagicDrawPillar(void);
void MagicDrawCharge(void);
void MagicDrawSparks(void);
void MagicDrawRings(void);
void MagicDrawBurst(void);

void MagicUpdateAttack(void) {
    MagicCosmoEffect* effect = CURRENT_EFFECT;
    MagicCosmoEffect* child;
    SVECTOR unused[6];
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 20) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRings)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame == 20) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCharge)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame == 50) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparks)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame == 135) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame >= 170 && effect->frame < 200 && effect->frame % 5 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSphere)];
        child->pos.vx = g_MagicTargetCenter.vx;
        child->pos.vy = g_MagicTargetCenter.vy;
        child->pos.vz = g_MagicTargetCenter.vz;
    }
    if (effect->frame == 140) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        g_AkaoCmd.opcode = 0x28;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&child->pos);
        g_AkaoCmd.params[1] = 0x182;
        AkaoExec();
    }
    if (effect->frame == 170) {
        BattleEffectRegister(MagicDrawFlash);
    }
    if (effect->frame == 170) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPillar)];
        child->pos.vx = g_MagicTargetCenter.vx;
        child->pos.vy = g_MagicTargetCenter.vy;
        child->pos.vz = g_MagicTargetCenter.vz;
        g_AkaoCmd.opcode = 0x28;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&child->pos);
        g_AkaoCmd.params[1] = 0x20D;
        AkaoExec();
        g_AkaoCmd.opcode = 0x29;
        g_AkaoCmd.params[0] = BattlePositionToStereoPan(&child->pos);
        g_AkaoCmd.params[1] = 0x25A;
        AkaoExec();
    }
    if (effect->frame == 230) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == 250) {
        BattleFixedPointRampUpdateInit(0, 12);
        g_BattleMenuLocked = 0;
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targets, s32 caster) {
    MagicCosmoEffect* effect;
    SVECTOR direction;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &g_MagicTargetCenter);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[10], &effect->pos);
    effect->pos.vy -= 1000;
    direction.vx = g_MagicTargetCenter.vx - effect->pos.vx;
    direction.vy = 0;
    direction.vz = g_MagicTargetCenter.vz - effect->pos.vz;
    BattleMatrixFromDirection(&direction, &g_MagicBurstBasis);
    effect->caster = caster;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0x1000, 16);
    g_AkaoCmd.opcode = 0x28;
    g_AkaoCmd.params[0] = BattlePositionToStereoPan(&effect->pos);
    g_AkaoCmd.params[1] = 0x128;
    AkaoExec();
    g_AkaoCmd.opcode = 0x29;
    g_AkaoCmd.params[0] = BattlePositionToStereoPan(&effect->pos);
    g_AkaoCmd.params[1] = 0x1AA;
    AkaoExec();
    g_BattleMenuLocked = 1;
}
