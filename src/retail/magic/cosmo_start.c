//! PSYQ=3.3 CC1=2.6.3
#include "cosmo.h"

#define CHARGE_FRAME 20 // the orb starts to grow above the caster, inside its rings
#define SPARKS_FRAME 50
#define BURST_FRAME 135
#define BEAM_FRAME 140
#define PILLAR_FRAME 170 // the beam has arrived at the targets
#define HIT_FRAME 230
#define ATTACK_FRAMES 250

#define PLAY_SOUND_AT(pos, op, sound)                                                                                  \
    g_AkaoCmd.opcode = op;                                                                                             \
    g_AkaoCmd.params[0] = BattlePositionToStereoPan(pos);                                                              \
    g_AkaoCmd.params[1] = sound;                                                                                       \
    AkaoExec()

extern s16 g_MagicTargets;
extern SVECTOR g_MagicTargetCenter;
extern u8 g_BattleMenuLocked;
extern u_long g_MagicTexture[];

// An orb gathers strength above the caster and sends a beam to the targets, where a pillar of light rises.
void MagicUpdateAttack(void) {
    MagicCosmoEffect* effect = CURRENT_EFFECT;
    MagicCosmoEffect* child;
    SVECTOR unused[6]; // the original reserves this space
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == CHARGE_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRings)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame == CHARGE_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCharge)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame == SPARKS_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSparks)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame == BURST_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame >= PILLAR_FRAME && effect->frame < PILLAR_FRAME + 30 && effect->frame % 5 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSphere)];
        child->pos.vx = g_MagicTargetCenter.vx;
        child->pos.vy = g_MagicTargetCenter.vy;
        child->pos.vz = g_MagicTargetCenter.vz;
    }
    if (effect->frame == BEAM_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        PLAY_SOUND_AT(&child->pos, AKAO_PLAY_SLOT2, 0x182);
    }
    if (effect->frame == PILLAR_FRAME) {
        BattleEffectRegister(MagicDrawFlash);
    }
    if (effect->frame == PILLAR_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPillar)];
        child->pos.vx = g_MagicTargetCenter.vx;
        child->pos.vy = g_MagicTargetCenter.vy;
        child->pos.vz = g_MagicTargetCenter.vz;
        PLAY_SOUND_AT(&child->pos, AKAO_PLAY_SLOT2, 0x20D);
        PLAY_SOUND_AT(&child->pos, AKAO_PLAY_SLOT1, 0x25A);
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (++effect->frame == ATTACK_FRAMES) {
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
    PLAY_SOUND_AT(&effect->pos, AKAO_PLAY_SLOT2, 0x128);
    PLAY_SOUND_AT(&effect->pos, AKAO_PLAY_SLOT1, 0x1AA);
    g_BattleMenuLocked = 1;
}
