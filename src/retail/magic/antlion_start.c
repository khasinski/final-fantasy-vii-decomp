//! PSYQ=3.5
// antlion
#include "antlion.h"

extern AntlionEffect g_BattleEffectSlots[];

// The ground works on everybody who is there, but only the targets are lost.
void MagicRegisterTarget(s32 index) {
    AntlionEffect* effect;
    u8 flags = g_BattleModels[index].specialFlags;

    if ((flags & BATTLE_MODEL_LOADED) && !(flags & BATTLE_MODEL_HIDDEN) && !(flags & BATTLE_MODEL_INACTIVE)) {
        if ((g_MagicTargetMask >> index) & 1) {
            effect = &g_BattleEffectSlots[BattleEffectRegister(MagicSwallowTarget)];
        } else {
            effect = &g_BattleEffectSlots[BattleEffectRegister(MagicSinkBystander)];
        }
        effect->startFrame = index;
    }
}

// Starts everything at once, after the camera had five frames.
void MagicUpdateAntlion(void) {
    AntlionEffect* effect = CURRENT_EFFECT;
    s32 frame;

    CompMatrix(&g_BattleWorldView.m, &g_MagicPlace, &g_MagicView);
    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 5) {
        } else {
            frame -= 5;
            if (frame < 30) {
                if (frame == 0) {
                    BattleEffectRegister(MagicUpdatePit);
                    BattleEffectRegister(MagicUpdateVortex);
                    BattleEffectRegister(MagicDrawPitEffect);
                    MagicAnimationRegister(7, 0, 0, MagicRegisterTarget);
                    BattleEffectRegister(MagicSpawnSandParticles);
                    BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x105, 0x17F, 0x27E);
                }
            } else {
                frame -= 30;
                if (frame < 60) {
                } else {
                    frame -= 60;
                    if (frame < 30) {
                    } else {
                        g_BattleMenuLocked = 0;
                        effect->startFrame = EFFECT_DONE;
                        BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0, 0, 0);
                    }
                }
            }
        }
        effect->frame++;
    }
}

void MagicStartAntlion(s32 targetMask, s32 caster) {
    SVECTOR unused; // the original reserves this space
    s32 angle; // never used, but the call and the frame of the function are there

    BattleSetLoadTimToVram(g_MagicTimData, 0, 0, 0);
    g_MagicTargetMask = targetMask;
    g_MagicPlace.t[2] = -2000;
    RotMatrixYXZ(&g_MagicPlaceAngle, &g_MagicPlace);
    angle = rand() % 0x1000;
    MagicSpawnCamera(g_MagicCameraScript, &g_MagicPlace, caster);
    BattleEffectRegister(MagicUpdateAntlion);
    g_BattleMenuLocked = 1;
}
