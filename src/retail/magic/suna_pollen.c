//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicPollenEffect;

typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicPollen;

extern MagicPollenEffect g_BattleEffectSlots[];
extern MagicPollenEffect g_BattleEffectSlots[];
extern MagicPollenEffect g_BattleEffectSlots[];
extern MagicPollenEffect g_BattleEffectSlots[];
extern MagicPollenEffect g_BattleEffectSlots[];
extern MagicPollen g_MagicPollen[200];

MagicPollen* MagicAddPollen(void);
void MagicDrawPollen(MagicPollenEffect* effect);

// Eight new grains a frame; ends when the last one is gone.
void MagicUpdatePollen(void) {
    MagicPollenEffect* effect = CURRENT_EFFECT;
    MagicPollen* pollen;
    s16 count;
    s16 i;

    MagicDrawPollen(effect);
    if (g_BattlePaused) {
        return;
    }
    effect->speed += 8;
    if (effect->frame >= 1 && effect->frame < 40) {
        for (i = 0; i < 8; i++) {
            pollen = MagicAddPollen();
            if (pollen != NULL) {
                pollen->radius = rand() % 512;
                pollen->angle = rand() & 0xFFF;
            }
        }
    }
    i = 0;
    count = 0;
    for (; i < 200; i++) {
        if (g_MagicPollen[i].active) {
            g_MagicPollen[i].angle -= 128;
            count++;
            if (++g_MagicPollen[i].frame == 25) {
                g_MagicPollen[i].active = 0;
            }
        }
    }
    if (++effect->frame >= 41 && count == 0) {
        effect->startFrame = EFFECT_DONE;
    }
}
