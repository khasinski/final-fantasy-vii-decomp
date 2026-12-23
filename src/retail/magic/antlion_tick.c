//! PSYQ=3.5
#include "antlion.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} AntlionMainEffect;

extern AntlionMainEffect g_BattleEffectSlots[];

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
