//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 target;
    s16 scale;
    s16 depthBias;
    s16 pad1A[3];
} SBeamSpawnEffect;

extern SBeamSpawnEffect g_BattleEffectSlots[];

void MagicSpawnSubBeams(void) {
    SBeamSpawnEffect* effect = CURRENT_EFFECT;
    SBeamSpawnEffect* beam;
    SBeamSpawnEffect* flash;

    if (!g_BattlePaused) {
        if ((s16)(effect->frame % 3) == 0) {
            beam = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSubBeam)];
            beam->pos.vx = g_MagicTargetCenter.vx + (rand() % 6000 - 3000);
            beam->pos.vy = 0;
            beam->pos.vz = g_MagicTargetCenter.vz + (rand() % 6000 - 3000);
            beam->depthBias = -300;
            beam->rot.vy = 0;
            beam->rot.vz = 0;
            beam->rot.vx = g_MagicBeamPitch;

            flash = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeamFlash)];
            flash->pos = beam->pos;
            flash->scale = 0x800;
        }
        if (++effect->frame >= 33) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicSpawnTargetBeam(s32 index, s32 arg) {
    SBeamSpawnEffect* child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMainImpact)];

    if ((g_MagicTargetMask >> index) & 1) {
        BattleGetPartPosition(index, g_BattleModels[index].boneIndices[0], &child->pos);
        child->pos.vy = 0;
        child->depthBias = g_BattleModels[index].collisionRadius;
        child->target = index;
    } else {
        child->pos.vx = g_MagicTargetCenter.vx + (rand() % 6000 - 3000);
        child->pos.vy = 0;
        child->pos.vz = g_MagicTargetCenter.vz + (rand() % 6000 - 3000);
        child->depthBias = 1000;
        child->target = -1;
    }
}

// The whole attack: the sight first, then a beam on every target and smaller ones around them.
void MagicUpdateSBeam(void) {
    SBeamSpawnEffect* effect = CURRENT_EFFECT;
    SBeamSpawnEffect* child;

    if (!g_BattlePaused) {
        if (effect->frame == 18) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBeamHits)];
            child->startFrame = 0;
            BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x246);
        }
        if (effect->frame == 90) {
            MagicAnimationRegister(0x3F0, 0, 5, MagicSpawnTargetBeam);
            BattleEffectRegister(MagicSpawnSubBeams);
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
