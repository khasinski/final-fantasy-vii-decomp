//! PSYQ=3.3 CC1=2.6.3
#include "titan_lift.h"
#include "titan.h"

typedef struct {
    s16 pad[2];
    SVECTOR pos;
    s16 padC[2];
    s16 direction;
} MagicSummonEvent;

extern s32 g_MagicPos[3];
extern SVECTOR g_MagicAngles;
extern s32 g_MagicHitTargets;
extern RECT g_MagicScreen;
extern SVECTOR g_MagicFlashStart;
extern SVECTOR g_MagicFlashEnd;

void MagicDrawRing(void);
void MagicTurnGround(void);
void MagicSetShake(s32 height, s32 decay);
void MagicDrawFlash(SVECTOR* pos, RECT* area);

void MagicUpdateSequence(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MagicSpriteEffect* added;
    MagicSummonEvent* event;
    s32 frame;
    s32 i;

    if (!g_BattlePaused) {
        frame = effect->frame;
        if (frame < 4) {
            if (frame == 3) {
                MagicDrawFlash(&g_MagicFlashStart, &g_MagicScreen);
            }
        } else if ((frame -= 4) < 15) {
            if (frame == 0) {
                BattleEffectRegister(MagicDrawRing);
                MagicSetShake(10, 0);
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x149, 0x14A, 0x14B);
            }
            if (frame == 10) {
                MagicSetShake(0, 0);
            }
        } else if ((frame -= 15) < 25) {
            if (frame == 0) {
                event = (MagicSummonEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
                event->pos.vx = g_MagicPos[0];
                event->pos.vy = 0;
                event->pos.vz = g_MagicPos[2];
                event->direction = g_MagicAngles.vy ^ 0x800;
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x14C, 0x14D, 0x14E);
            }
        } else if ((frame -= 25) < 20) {
        } else if ((frame -= 20) < 15) {
            if (frame == 10) {
                MagicSetShake(10, 0);
            }
        } else if ((frame -= 15) < 10) {
        } else if ((frame -= 10) < 10) {
            if (frame == 9) {
                MagicDrawFlash(&g_MagicFlashEnd, &g_MagicScreen);
            }
        } else if ((frame -= 10) < 30) {
            if (frame == 0) {
                added = &g_BattleEffectSlots[BattleEffectRegister(MagicTurnGround)];
                added->pos.vx = 0;
                added->pos.vy = 0;
                added->pos.vz = 5000;
            }
            if (frame == 10) {
                MagicSetShake(0, 0);
            }
        } else if ((frame -= 30) < 5) {
        } else if ((frame -= 5) < 15) {
            if (frame == 0) {
                BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x14F, 0x150, 0x151);
            }
        } else if ((frame -= 15) < 10) {
        } else if ((frame -= 10) < 5) {
        } else if ((frame -= 5) < 15) {
            if (frame == 0) {
                for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                    if ((g_MagicTargets >> i) & 1) {
                        g_BattleModels[i].rootTrans = g_MagicTargetPos[i];
                        g_BattleModels[i].rootRot.vx = 0;
                    }
                }
                MagicSetShake(100, 6);
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, 0x152, 0x153, 0x154);
            }
        } else if ((frame -= 20) < 20) {
            if (frame == 0) {
                for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                    if ((g_MagicHitTargets >> i) & 1) {
                        BattleQueueTargetImpact(i);
                    }
                }
            }
        } else {
            MagicSetShake(0, 0);
            g_BattleStageHideFlags = 0;
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
