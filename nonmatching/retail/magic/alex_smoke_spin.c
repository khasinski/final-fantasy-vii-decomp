//! PSYQ=3.3 CC1=2.6.3
#include "alex.h"

void MagicDrawAlexSmoke(SVECTOR* pos, s32 frame, s16 scale) {
    MagicSetBillboardAt(pos, scale, 0);
    g_MagicSmokeDesc.frame = frame;
    g_BattlePrim = BattleSpriteAnimAdd((SpriteRenderDesc*)&g_MagicSmokeDesc, g_cDb->ot, 12, g_BattlePrim);
}

void MagicUpdateSpinSmoke(AlexSubSlot* slot) {
    s32 s;
    s32 c;
    s16 nx;

    MagicDrawAlexSmoke(&slot->pos, slot->frame, slot->scale);
    if (!g_BattlePaused) {
        slot->frame++;
        if (slot->frame > g_MagicSmokeMaxFrame) {
            slot->state = -1;
        } else {
            slot->pos.vy += slot->vel.vy;
            s = rsin(slot->vel.vx);
            c = rcos(slot->vel.vx);
            nx = (c * slot->pos.vx + s * slot->pos.vz) >> 12;
            slot->pos.vx = nx;
            slot->pos.vz = (-s * nx + c * slot->pos.vz) >> 12;
        }
    }
}
