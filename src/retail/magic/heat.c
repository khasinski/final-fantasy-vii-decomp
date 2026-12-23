//! PSYQ=3.3 CC1=2.6.3

#include "heat.h"

// Raise the orb and the wave, flash the screen and hit every target.
void MagicUpdateHeat(void) {
    MagicHeatEffect* effect = CURRENT_EFFECT;
    MagicHeatEffect* child;
    s16 i;
    SVECTOR unused[6]; // the original reserves this space

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOrb)];
            child->pos.vx = 0;
            child->pos.vy = -1200;
            child->pos.vz = 0;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWave)];
            child->pos.vx = 0;
            child->pos.vy = -1200;
            child->pos.vz = 0;
#ifdef HEAT_DARKEN
            g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
            BattleFixedPointRampUpdateInit(0x1000, 16);
#endif
        }
        if (effect->frame == 12) {
            BattleEffectRegister(MagicUpdateFlash);
        }
        if (effect->frame == 28) {
            BattleFixedPointRampUpdateInit(0, 16);
        }
        if (effect->frame == 35) {
            for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    BattleQueueTargetImpact(i);
                }
            }
        }
        if (++effect->frame == 50) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicStart(s32 targetMask, s32 caster) {
    MagicHeatEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targetMask;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateHeat)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleEntityGetCenter(targetMask, &effect->velocity); // neither place is used: the wave runs out from the origin
#ifdef HEAT_DARKEN
    BattlePlaySoundAtActor(0x164, caster, 0);
#endif
}
