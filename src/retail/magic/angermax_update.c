//! PSYQ=3.3 CC1=2.6.3
#include "angermax.h"

typedef struct {
    s16 target;
    s16 pad02[7];
    s16 index;
} MagicSequenceEvent;

extern s32 g_MagicTarget;
extern s16 g_MagicHitFrames[];
extern u8 g_BattleTargetSlots[];

void MagicDrawBlade(void);
void MagicSpawnHit(s32 target);

void MagicUpdateHits(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    MagicSequenceEvent* event;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 8) {
        BattleAkaoCommand(AKAO_PLAY_SLOT2, BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans), 0x111);
    }
    if (effect->frame == g_MagicHitFrames[effect->startFrame]) {
        g_MagicTarget = g_BattleTargetSlots[effect->startFrame];
        if (g_MagicTarget != 0xFF) {
            BattleEffectRegister(MagicDrawBlade);
            MagicSpawnHit(g_MagicTarget);
            event = (MagicSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
            event->target = g_MagicTarget;
            event->index = effect->startFrame++;
            BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&g_BattleModels[g_MagicTarget].rootTrans),
                              0xF);
        } else {
            BattleAkaoCommand(AKAO_PLAY_SLOT2, AKAO_PAN_CENTER, 0);
            effect->startFrame = EFFECT_DONE;
        }
    }
    effect->frame++;
}
