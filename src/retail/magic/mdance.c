//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#include <magic/magic_private.h>

enum { EFFECT_MODEL = 3 };

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 pad0E[2];
    s16 target;
    s16 part;
    s16 tpage;
    s16 pad18[4];
} MagicDanceEffect;

extern MagicDanceEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern MagicDanceEffect* g_MagicPageTask;

void MagicUpdateMixedSparkles(void);

void MagicSpawnSparkles(s16 target, s16 caster) {
    MagicDanceEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMixedSparkles)];

    effect->target = target;
    effect->part = 0;
    effect->tpage = 0x3A;
}

void MagicStartSparkles(s32 targets, s32 caster) {
    MagicAnimationRegister(targets, caster, BattleCountSetBits(targets) >= 5 ? 10 : 0, MagicSpawnSparkles);
    BattleAkaoCommand(0x29, BattleEntityGetStereoPan(targets), 8);
}

// The moogle: it turns around half way through its dance.
void MagicUpdateDancer(void) {
    MagicDanceEffect* effect;
    EffectModelStartEvent* event;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 6) {
        event = (EffectModelStartEvent*)BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
        event->Pos = effect->pos;
        event->RotY = effect->angle + 0x800;
    }
    if (effect->frame == 21 || effect->frame == 29 || effect->frame == 37 || effect->frame == 44 ||
        effect->frame == 50) {
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&effect->pos), 0x263);
    }
    if (effect->frame == 36) {
        g_BattleModels[EFFECT_MODEL].rootRot.vy += 0x800;
    }
    if (effect->frame == 50) {
        BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
        effect->startFrame = EFFECT_DONE;
    }
    if (effect->frame == 48) {
        MagicStartSparkles(g_MagicTargets, g_MagicCaster);
    }
    effect->frame++;
}

void MagicBeginDance(void) {
    MagicDanceEffect* effect = CURRENT_EFFECT;

    effect->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDancer)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->angle = g_BattleModels[g_MagicCaster].rootRot.vy;
    if (effect->angle == 0x800) {
        effect->pos.vz += 900;
    } else {
        effect->pos.vz -= 900;
    }
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleEffectRegister(MagicBeginDance);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
}
