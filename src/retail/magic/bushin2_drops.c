//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define DROP_COUNT 200
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

// Slots of their own, laid out like those of the effects.
typedef struct {
    s16 state; // 1 while in use, EFFECT_DONE at its end
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 kind;
    s16 pad18[2];
    s16 pad1C[2];
} MagicDrop;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation; // of the attack: where the target is
    s16 angle;
    s16 pad16;
    s16 length;
    s16 growth;
    s16 pad1C[2];
} MagicBeamEffect;

extern MagicBeamEffect g_BattleEffectSlots[];
extern MagicDrop g_MagicDrops[DROP_COUNT];
extern s16 g_MagicDropIndex;
extern s16 g_MagicDone;

void MagicDrawDrop(void);

// Draws the drops until the flash is over.
void MagicUpdateDrops(void) {
    MagicBeamEffect* effect = CURRENT_EFFECT;
    MagicDrop* drop = g_MagicDrops;

    for (g_MagicDropIndex = 0; g_MagicDropIndex < DROP_COUNT; g_MagicDropIndex++, drop++) {
        if (drop->state == 1) {
            MagicDrawDrop();
            if (drop->state == EFFECT_DONE) {
                drop->frame = 0;
                drop->state = 0;
            }
        }
    }
    if (g_MagicDone == 1) {
        effect->startFrame = EFFECT_DONE;
    }
}
