//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct TifaSmokeSlot {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 padC;
    s16 velY;
    s16 pad10;
    s16 accelY;
    s16 scale;
    s16 pad16[3];
    s16 duration;
    s16 delay;
} TifaSmokeSlot;

typedef struct TifaSpriteDesc {
    void* data;
    CVECTOR color;
} TifaSpriteDesc;

extern TifaSmokeSlot g_BattleEffectSlots[];
extern TifaSpriteDesc g_MagicTifaSmokeDesc;

void MagicTifaSmokeRise(void) {
    TifaSmokeSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 c;

    if (slot->frame < slot->delay) {
        if (g_BattlePaused == 0) {
            slot->frame++;
        }
        return;
    }

    if (slot->frame >= 2) {
        c = -128 - ((slot->frame - 2) << 4);
    } else {
        c = 0x80;
    }

    g_MagicTifaSmokeDesc.color.b = c;
    g_MagicTifaSmokeDesc.color.g = c;
    g_MagicTifaSmokeDesc.color.r = c;

    BattleSetBillboardMatrix(&slot->pos, slot->scale, -(slot->scale >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicTifaSmokeDesc, g_cDb->ot, 12, g_MagicPrimBuffer);

    if (slot->frame >= slot->duration) {
        slot->state = -1;
    }

    if (g_BattlePaused == 0) {
        slot->pos.vy += slot->velY;
        slot->velY += slot->accelY;
        if (slot->velY > 0) {
            slot->velY >>= 1;
        }
        slot->accelY += slot->accelY >> 5;
        slot->frame++;
    }
}
