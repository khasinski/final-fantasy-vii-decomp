//! PSYQ=3.3 CC1=2.6.3
#include "angermax.h"

#define SWING_SOUND_FRAME 8
#define NO_TARGET 0xFF // ends g_BattleTargetSlots

extern s32 g_MagicTarget;
extern s16 g_MagicHitFrames[];
extern u8 g_BattleTargetSlots[];

void MagicDrawBlade(void);
void MagicSpawnHit(s32 target);

// Walks through the frames of the hits until there is no target left.
void MagicUpdateHits(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    TargetSequenceEvent* event;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == SWING_SOUND_FRAME) {
        BattleAkaoCommand(AKAO_PLAY_SLOT2, BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans), 0x111);
    }
    if (effect->frame == g_MagicHitFrames[effect->startFrame]) {
        g_MagicTarget = g_BattleTargetSlots[effect->startFrame];
        if (g_MagicTarget != NO_TARGET) {
            BattleEffectRegister(MagicDrawBlade);
            MagicSpawnHit(g_MagicTarget);
            event = (TargetSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
            event->target = g_MagicTarget;
            event->hit = effect->startFrame++;
            BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&g_BattleModels[g_MagicTarget].rootTrans),
                              0xF);
        } else {
            BattleAkaoCommand(AKAO_PLAY_SLOT2, AKAO_PAN_CENTER, 0);
            effect->startFrame = EFFECT_DONE;
        }
    }
    effect->frame++;
}
