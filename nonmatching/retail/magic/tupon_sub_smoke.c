//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[6];
    s16 scale;
    s16 pad1A;
} TuponSubSmoke;

void MagicDrawSubSmokeA(TuponSubSmoke* slot) {
    MagicSetBillboardAt(&slot->pos, slot->scale, -1000);
    g_MagicSmokeDescA.frame = slot->frame;
    g_BattlePrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicSmokeDescA, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= g_MagicSmokeMaxFrame) {
            slot->state = -1;
        }
    }
}

void MagicDrawSubSmokeB(TuponSubSmoke* slot) {
    BattleSetBillboardMatrix(&slot->pos, slot->scale, -1000);
    g_MagicSmokeDescB.frame = slot->frame;
    g_BattlePrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicSmokeDescB, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame >= g_MagicSmokeMaxFrame) {
            slot->state = -1;
        }
    }
}
