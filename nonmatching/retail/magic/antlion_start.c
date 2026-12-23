//! PSYQ=3.5
#include "antlion.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} AntlionMainEffect;

extern AntlionMainEffect g_BattleEffectSlots[];

void MagicRegisterTarget(s32 index) {
    u8 flags = g_BattleModels[index].specialFlags;
    AntlionMainEffect* slot;

    if ((flags & 0x80) && !(flags & 0x4) && !(flags & 0x2)) {
        slot = &g_BattleEffectSlots[BattleEffectRegister(
            ((g_MagicTargetMask >> index) & 1) ? MagicSinkTargetAlt : MagicSinkTarget
        )];
        slot->state = index;
    }
}

void MagicTickAntlion(void) {
    AntlionMainEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    CompMatrix(&g_BattleWorldView.m, &g_MagicPlace, &g_MagicView);
    if (!g_BattlePaused) {
        frame = slot->frame;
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
                    BattleAkaoCommand(0x22, 0x40, 0x105, 0x17F, 0x27E);
                }
            } else {
                frame -= 30;
                if (frame < 60) {
                } else {
                    frame -= 60;
                    if (frame < 30) {
                    } else {
                        g_BattleMenuLocked = 0;
                        slot->state = -1;
                        BattleAkaoCommand(0x22, 0x40, 0, 0, 0);
                    }
                }
            }
        }
        slot->frame++;
    }
}

void MagicStartAntlion(s32 targetMask, s32 arg1) {
    BattleSetLoadTimToVram(g_MagicTimData, 0, 0, 0);
    g_MagicTargetMask = targetMask;
    g_MagicPlace.t[2] = -2000;
    RotMatrixYXZ(&g_MagicPitRot, &g_MagicPlace);
    rand();
    MagicInitAnchor(g_MagicAnchorData, &g_MagicPlace, arg1);
    BattleEffectRegister(MagicTickAntlion);
    g_BattleMenuLocked = 1;
}
