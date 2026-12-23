//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct HadesFogSlot {
    s16 state;
    s16 frame;
    s16 x;
    s16 y;
    s16 z;
    s16 pad0A[8];
    s16 param1A;
    s16 param1C;
    s16 pad1E;
} HadesFogSlot;

extern HadesFogSlot g_BattleEffectSlots[];
extern s32 g_MagicHadesFogFlag0;
extern s32 g_MagicHadesFogFlag1;
extern s32 g_MagicHadesFogFlag2;
extern s32 g_MagicHadesFogTimer;
void MagicHadesFogUpdate(void);

void MagicHadesFogStart(void) {
    HadesFogSlot* slot;
    HadesFogSlot* child;

    if (g_BattlePaused == 0) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 8) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicHadesFogUpdate)];
            child->param1A = -3400;
            child->z = 0;
            child->x = 0;
            child->y = 0;
            child->param1C = 31;
            g_MagicHadesFogTimer = 5;
            g_MagicHadesFogFlag2 = 0;
            g_MagicHadesFogFlag1 = 0;
            g_MagicHadesFogFlag0 = 0;
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
