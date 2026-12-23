//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define ORB_COUNT 150
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

// Slots of their own, laid out like those of the effects.
typedef struct {
    s16 state; // 1 while in use, EFFECT_DONE at its end
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 radius;
    s16 scale;
    s16 picture;
    s16 pad1C[2];
} MagicOrb;

extern MagicOrb g_BattleEffectSlots[];
extern MagicOrb g_MagicOrbs[ORB_COUNT];
extern s16 g_MagicOrbIndex;
extern s16 g_MagicFlashDone;
extern u_long g_MagicTexture[];

void MagicDrawOrb(void);
void MagicDrawFlash(void);
void MagicSpawnPath(s32 target, s32 caster);

// Draws the orbs until the flash is over.
void MagicUpdateOrbs(void) {
    MagicOrb* effect = CURRENT_EFFECT;
    MagicOrb* orb = g_MagicOrbs;

    for (g_MagicOrbIndex = 0; g_MagicOrbIndex < ORB_COUNT; g_MagicOrbIndex++, orb++) {
        if (orb->state == 1) {
            MagicDrawOrb();
            if (orb->state == EFFECT_DONE) {
                orb->frame = 0;
                orb->state = 0;
            }
        }
    }
    if (g_MagicFlashDone == 1) {
        effect->state = EFFECT_DONE;
    }
}

void MagicInitOrbs(void) {
    MagicOrb* orb = g_MagicOrbs;
    s16 i;

    for (i = 0; i < ORB_COUNT; i++) {
        orb->frame = 0;
        orb->state = 0;
        orb++;
    }
    BattleEffectRegister(MagicUpdateOrbs);
}

// Returns an index, or beeps if there is none left.
s16 MagicAddOrb(void) {
    MagicOrb* orb = g_MagicOrbs;
    s16 i;

    for (i = 0; i < ORB_COUNT; i++, orb++) {
        if (orb->state == 0) {
            orb->state = 1;
            return i;
        }
    }
    BattlePlaySoundAtActor(6, -1, 0x40);
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnPath);
    BattlePlaySoundAtActor(0x11E, caster, 0);
    MagicInitOrbs();
    BattleEffectRegister(MagicDrawFlash);
}
