//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct NanntokaWaveSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} NanntokaWaveSlot;

typedef struct NanntokaWaveEntry {
    u32 uv0;
    u32 uv1;
} NanntokaWaveEntry;

extern NanntokaWaveSlot g_BattleEffectSlots[];
extern NanntokaWaveEntry g_MagicWaveTable[];

void MagicNanntokaWave(void) {
    NanntokaWaveSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    POLY_FT4* poly = (POLY_FT4*)g_MagicPrimBuffer;
    u32 uv0 = g_MagicWaveTable[slot->frame].uv0;
    u32 uv1 = g_MagicWaveTable[slot->frame].uv1;
    u32 xy0 = 0;
    u32 xy1 = 320;
    s32 i;

    for (i = 0; i < 170; i++) {
        u32 vOff;
        *(u32*)&poly->x0 = xy0;
        *(u32*)&poly->x1 = xy1;
        *(u32*)&poly->x3 = xy1 + 0x20000;
        setlen(poly, 9);
        *(u32*)&poly->x2 = xy0 + 0x20000;
        *(u32*)&poly->r0 = 0x00606060;
        setcode(poly, 0x2E);
        xy0 += 0x10000;
        xy1 += 0x10000;

        vOff = ((i * 7) / 10) << 8;
        *(u32*)&poly->u0 = uv0 + vOff;
        *(u32*)&poly->u1 = uv1 + vOff;
        *(u32*)&poly->u2 = uv0 + vOff + 0x10000;
        *(u32*)&poly->u3 = uv1 + vOff + 0x10000;

        addPrim(&g_cDb->ot[4], poly);
        poly++;
    }

    g_MagicPrimBuffer = poly;
    if (slot->frame >= 9) {
        slot->state = -1;
    }
    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}
