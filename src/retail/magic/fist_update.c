//! PSYQ=3.3 CC1=2.6.3

#include "fist.h"

#ifndef FIST_HIT_ICON
#define FIST_HIT_ICON 0x3A
#endif

void MagicUpdateFists(void) {
    MagicFistEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicFistEffect* fist;
    SVECTOR unused[5]; // the original reserves this space

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        fist = &g_BattleEffectSlots[BattleEffectRegister(MagicMoveFist)];
        BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[6], &fist->pos);
        fist->velocity.vx = (effect->velocity.vx - fist->pos.vx) / g_MagicFlightTime;
        fist->velocity.vy = (effect->velocity.vy - fist->pos.vy) / g_MagicFlightTime;
        fist->velocity.vz = (effect->velocity.vz - fist->pos.vz) / g_MagicFlightTime;
        fist->hand = 0;
        BattleSpawnFloatingIconAt(&fist->pos, 0x27, 0);
        if (g_MagicBothFists == 1) {
            fist = &g_BattleEffectSlots[BattleEffectRegister(MagicMoveFist)];
            BattleGetPartPosition(effect->caster, g_BattleModels[effect->caster].boneIndices[7], &fist->pos);
            fist->velocity.vx = (effect->velocity.vx - fist->pos.vx) / g_MagicFlightTime;
            fist->velocity.vy = (effect->velocity.vy - fist->pos.vy) / g_MagicFlightTime;
            fist->velocity.vz = (effect->velocity.vz - fist->pos.vz) / g_MagicFlightTime;
            fist->hand = 1;
            BattleSpawnFloatingIconAt(&fist->pos, 0x27, 0);
        }
    }
    if (effect->frame == g_MagicFlightTime) {
        BattleEffectRegister(MagicFlashScreen);
        BattleSpawnFloatingIconAtPart(effect->target, FIST_HIT_ICON, 0x1000);
        BattleQueueTargetImpact(effect->target);
        BattlePlaySoundAtActor(0x14, effect->target, 0);
    }
    if (++effect->frame == 30) {
        effect->startFrame = EFFECT_DONE;
    }
}
