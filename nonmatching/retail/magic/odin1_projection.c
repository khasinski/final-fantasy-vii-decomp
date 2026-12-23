//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct Odin1ProjectionSlot {
    s16 state;
    s16 frame;
    s16 start;
    s16 end;
    s16 duration;
    s16 pad[11];
} Odin1ProjectionSlot;

extern Odin1ProjectionSlot g_BattleEffectSlots[];
extern s16 g_BattleProjection;

void MagicOdin1LerpProjection(void) {
    Odin1ProjectionSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 t = (slot->frame << 12) / slot->duration;

    g_BattleProjection = slot->start + (((slot->end - slot->start) * t) >> 12);

    if (g_BattlePaused == 0) {
        slot->frame++;
        if (slot->frame >= slot->duration) {
            slot->state = -1;
        }
    }
}
