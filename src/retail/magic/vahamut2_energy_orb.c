//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"


void MagicDrawEnergyOrb(void) {
    Vahamut2Effect* effect = SELF;
    s32 frame = effect->frame;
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
            effect->state = -1;
            return;
        }
    }

    MagicSetSpriteMatrix(&effect->pos, effect->scale, 0);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicOrbDesc, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
    }
}
