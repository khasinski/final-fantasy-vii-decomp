//! PSYQ=3.3 CC1=2.6.3 COMM=true
// The queue of animations in the first Japanese release: its cameras know all targets as 0xFF.
#include "battle/battle_private.h"
#include <libetc.h>

#define CURRENT_QUEUE_TARGET (g_BattleQueueTargets[g_BattleActionQueue[g_BattleQueue1Index].targetIndex])

void BattleQueue1InitPlayAnim(void);
void BattleQueue1AddNewTarg(void);
void BattleQueue1UpdateTargMasks(void);
void BattleUpdateRender(void);

#define ALL_TARGETS 0xFF

void BattleQueue1Execute(void) {
    s32 actor;
    s32 effect;

    while (g_BattleActionQueue[g_BattleQueue1Index].actorSlot != -1) {
        switch (g_BattleActionQueue[g_BattleQueue1Index].type) {
        case ACTION_SHOW_STATUS:
            g_BattleModels[g_BattleActionQueue[g_BattleQueue1Index].actorSlot].animControlFlags |=
                ANIM_CTRL_STATUS_CHANGED;
            g_BattleActorStates[g_BattleActionQueue[g_BattleQueue1Index].actorSlot].status =
                g_BattleData.actors[g_BattleActionQueue[g_BattleQueue1Index].actorSlot].status;
            actor = g_BattleActionQueue[g_BattleQueue1Index].actorSlot;
            if (g_BattleActorStates[actor].status != STATUS_SADNESS &&
                g_BattleActorStates[actor].status != STATUS_FURY) {
                g_BattleModels[actor].rootRot.vy = g_BattleModels[actor].defaultRotY;
            }
            BattleUpdateRender();
            g_BattleQueue1Index++;
            break;
        case ACTION_FADE_TO_BLACK:
            BattleDetachedRegister(BattleFadeToBlackTick);
            BattleUpdateRender();
            g_BattleQueue1Index++;
            break;
        case ACTION_MESSAGE:
            BattleShowMessage(g_BattleActionQueue[g_BattleQueue1Index].param,
                              (u8)g_BattleActionQueue[g_BattleQueue1Index].animId,
                              (u8)g_BattleActionQueue[g_BattleQueue1Index].actionId,
                              (u8)g_BattleActionQueue[g_BattleQueue1Index].attackEffectId);
            BattleUpdateRender();
            g_BattleQueue1Index++;
            break;
        case ACTION_SCALE:
            if (g_BattleActorsReady != 0) {
                g_BattleActorsReady = 0;
                SCRATCH_S32(1) = g_BattleActionQueue[g_BattleQueue1Index].animId << 8;
                SCRATCH_S32(2) = g_BattleModels[g_BattleActionQueue[g_BattleQueue1Index].actorSlot].scale;
                effect = BattleEffectRegister(BattleQueuedModelScaleTick);
                if (SCRATCH_S32(1) < SCRATCH_S32(2)) {
                    g_BattleEffectSlots[effect].modelScale.scaleStep =
                        (SCRATCH_S32(2) - SCRATCH_S32(1)) / g_BattleActionQueue[g_BattleQueue1Index].param;
                } else {
                    g_BattleEffectSlots[effect].modelScale.scaleStep =
                        (SCRATCH_S32(1) - SCRATCH_S32(2)) / g_BattleActionQueue[g_BattleQueue1Index].param;
                }
                g_BattleModels[g_BattleActionQueue[g_BattleQueue1Index].actorSlot].ready = 0;
                g_BattleEffectSlots[effect].modelScale.actor = g_BattleActionQueue[g_BattleQueue1Index].actorSlot;
                g_BattleEffectSlots[effect].modelScale.framesLeft = g_BattleActionQueue[g_BattleQueue1Index].param;
                g_BattleActionQueue[g_BattleQueue1Index].cameraId = CAM_SCRIPT_IDLE;
            }
            BattleUpdateRender();
            if (g_BattleActorsReady != 0) {
                g_BattleQueue1Index++;
            }
            break;
        case ACTION_EFFECT_ONLY:
            if (g_BattleActorsReady != 0) {
                g_BattleActorsReady = 0;
                BattleQueue1CameraInit();
                g_BattleActingSlot = CURRENT_QUEUE_TARGET.sourceSlot;
                g_BattleModels[g_BattleActingSlot].ready = 1;
                BattleQueue1InitPlayAnim();
                g_BattleActionTargetCount = 0;
                while (CURRENT_QUEUE_TARGET.targetSlot != -1) {
                    BattleQueue1AddNewTarg();
                    g_BattleActionQueue[g_BattleQueue1Index].targetIndex++;
                }
                g_BattleEffectOnlyAction = 1;
                BattleQueue1UpdateTargMasks();
            }
            BattleUpdateRender();
            if (g_BattleActorsReady != 0) {
                g_BattleQueue1Index++;
            }
            break;
        case ACTION_ATTACK:
            if (g_BattleActorsReady != 0) {
                g_BattleActorsReady = 0;
                BattleQueue1CameraInit();
                g_BattleActingSlot = (u8)g_BattleActionQueue[g_BattleQueue1Index].actorSlot;
                g_BattleModels[g_BattleActingSlot].animControlFlags |= ANIM_CTRL_RESTART;
                g_BattleModels[g_BattleActingSlot].ready = 0;
                BattleQueue1InitPlayAnim();
                g_BattleActionTargetCount = 0;
                while (CURRENT_QUEUE_TARGET.targetSlot != -1) {
                    g_BattleCoveredActor = CURRENT_QUEUE_TARGET.sourceSlot;
                    BattleQueue1AddNewTarg();
                    if (g_BattleActionTargetCount == 1) {
                        g_BattleCameraFocusSlot = g_BattleTargetActor = g_BattleHitActor =
                            CURRENT_QUEUE_TARGET.targetSlot;
                        if (CURRENT_QUEUE_TARGET.hurtAnimScript == 9) {
                            g_BattleTargetActor = CURRENT_QUEUE_TARGET.sourceSlot;
                        }
                        g_BattleMultiTarget = 0;
                    } else {
                        g_BattleHitActor = ALL_TARGETS;
                        g_BattleCameraFocusSlot = ALL_TARGETS;
                        g_BattleTargetActor = ALL_TARGETS;
                        g_BattleMultiTarget = 1;
                    }
                    g_BattleActionQueue[g_BattleQueue1Index].targetIndex++;
                }
                BattleQueue1UpdateTargMasks();
            }
            g_BattleEffectOnlyAction = 0;
            BattleUpdateRender();
            if (g_BattleActorsReady != 0) {
                g_BattleQueue1Index++;
            }
            break;
        }
    }
    g_BattleQueue1Index = 0;
    BattleUpdateRender();
}
