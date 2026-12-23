//! PSYQ=3.5
#include "antlion.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} AntlionPitEffect;

extern AntlionPitEffect g_BattleEffectSlots[];

void MagicDrawPitEffect(void) {
    AntlionPitEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    if (slot->frame < 120) {
        MagicDrawPit(&g_MagicView);
    } else {
        slot->state = -1;
        return;
    }

    if (!g_BattlePaused) {
        slot->frame++;
    }
}
