//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad[14];
} CatastroShakeEffect;

extern CatastroShakeEffect g_BattleEffectSlots[];

void MagicShakeScreen(void) {
    CatastroShakeEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    if (g_BattlePaused != 0) {
        return;
    }

    if (slot->frame & 1) {
        g_BattleWorldView.u.trans.vy = 100;
    } else {
        g_BattleWorldView.u.trans.vy = -100;
    }

    slot->frame++;
    if (slot->frame >= 100) {
        g_BattleWorldView.u.trans.vy = 0;
        slot->startFrame = EFFECT_DONE;
    }
}
