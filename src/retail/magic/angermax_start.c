//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 index; // of the hit
    s16 frame;
    s16 pad04[14];
} MagicSlashEffect;

typedef struct {
    s16 target;
    s16 pad02[7];
    s16 index;
} MagicSequenceEvent;

extern MagicSlashEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern s32 g_MagicTarget;
extern s16 g_MagicHitFrames[];
extern u8 g_BattleTargetSlots[];
extern u_long g_MagicTexture[];

void MagicDrawBlade(void);
void MagicSpawnHit(s32 target);

void MagicUpdateHits(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    MagicSequenceEvent* event;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 8) {
        BattleAkaoCommand(0x28, BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans), 0x111);
    }
    if (effect->frame == g_MagicHitFrames[effect->index]) {
        g_MagicTarget = g_BattleTargetSlots[effect->index];
        if (g_MagicTarget != 0xFF) {
            BattleEffectRegister(MagicDrawBlade);
            MagicSpawnHit(g_MagicTarget);
            event = (MagicSequenceEvent*)BattleEventQueuePush(BATTLE_EVENT_TARGET_SEQUENCE);
            event->target = g_MagicTarget;
            event->index = effect->index++;
            BattleAkaoCommand(0x29, BattlePositionToStereoPan(&g_BattleModels[g_MagicTarget].rootTrans), 0xF);
        } else {
            BattleAkaoCommand(0x28, 0x40, 0);
            effect->index = EFFECT_DONE;
        }
    }
    effect->frame++;
}
