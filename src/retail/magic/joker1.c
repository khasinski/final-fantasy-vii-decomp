//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 facing;
    s16 pad0E[9];
} MagicJokerEffect;

#define SOUND_FRAME 17
#define LEAVE_FRAME 32
#define HIT_FRAME 36
#define ATTACK_FRAMES 50

extern MagicJokerEffect g_BattleEffectSlots[];
extern s32 g_MagicFirstTarget;

// The effect model appears at the target.
void MagicUpdateJoker(void) {
    MagicJokerEffect* effect = CURRENT_EFFECT;
    EffectModelStartEvent* event;

    if (effect->frame == 1) {
        event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->Pos = effect->pos;
        event->RotY = effect->facing;
    } else if (effect->frame == SOUND_FRAME) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0x1A4);
    } else if (effect->frame == LEAVE_FRAME) {
        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
    }
    if (effect->frame >= ATTACK_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == HIT_FRAME) {
            BattleQueueTargetImpact(g_MagicFirstTarget);
        }
        effect->frame++;
    }
}

void MagicBeginJoker(void) {
    MagicJokerEffect* effect = CURRENT_EFFECT;

    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateJoker)];
    BattleGetPartPosition(g_MagicFirstTarget, g_BattleModels[g_MagicFirstTarget].boneIndices[10], &effect->pos);
    effect->facing = g_BattleModels[g_MagicFirstTarget].rootRot.vy;
}

void MagicCardResolve(s32 target, s32 caster) {
    BattleEffectRegister(MagicBeginJoker);
}
