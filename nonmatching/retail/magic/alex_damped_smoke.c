//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    s16 pad14[2];
    s16 scale;
    s16 pad1A[3];
} AlexDampedSmokeEffect;

extern AlexDampedSmokeEffect g_BattleEffectSlots[];

void MagicUpdateDampedSmoke(void) {
    AlexDampedSmokeEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    MagicDrawAlexSmoke(&slot->pos, slot->frame, slot->scale);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= g_MagicSmokeMaxFrame) {
            slot->state = -1;
        } else {
            slot->pos.vx += slot->vel.vx;
            slot->pos.vy += slot->vel.vy;
            slot->pos.vz += slot->vel.vz;
            slot->vel.vx = (slot->vel.vx * 15) >> 4;
            slot->vel.vz = (slot->vel.vz * 15) >> 4;
        }
    }
}

void MagicUpdateSubSmokeDamped(AlexSubSlot* slot) {
    MagicSetBillboardAt(&slot->pos, slot->scale, 0);
    g_MagicSmokeDesc2.frame = ((slot->frame * g_MagicSmokeMaxFrame) / 10) | 0x8000;
    g_BattlePrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicSmokeDesc2, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= 10) {
            slot->state = -1;
        } else {
            slot->pos.vx += slot->vel.vx;
            slot->pos.vy += slot->vel.vy;
            slot->pos.vz += slot->vel.vz;
            slot->vel.vx = (slot->vel.vx * 7) >> 3;
            slot->vel.vy = (slot->vel.vy * 7) >> 3;
            slot->vel.vz = (slot->vel.vz * 7) >> 3;
        }
    }
}
