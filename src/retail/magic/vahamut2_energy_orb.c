//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    s16 pad14[2];
    s16 scale;
    s16 pad1A[3];
} Vahamut2OrbEffect;

extern Vahamut2OrbEffect g_BattleEffectSlots[];

void MagicDrawEnergyOrb(void) {
    Vahamut2OrbEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 p;

    if (frame < 10) {
        p = (frame << 12) / 10;
        SetFarColor(0, 0, 0);
        DpqColor(&g_MagicOrbBaseColor, 0x1000 - p, &g_MagicOrbDesc.color);
    } else {
        frame -= 10;
        if (frame < 10) {
            *(u32*)&g_MagicOrbDesc.color = 0x2E808080;
        } else {
            slot->state = -1;
            return;
        }
    }

    MagicSetBillboardAt(&slot->pos, slot->scale, 0);
    g_BattlePrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicOrbDesc, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
        slot->pos.vx += slot->vel.vx;
        slot->pos.vy += slot->vel.vy;
        slot->pos.vz += slot->vel.vz;
    }
}
