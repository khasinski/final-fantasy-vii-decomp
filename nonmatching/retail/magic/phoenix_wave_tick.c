//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct PhoenixWaveSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} PhoenixWaveSlot;

typedef struct PhoenixWaveQuad {
    SVECTOR* v[4];
    POLY_FT4 poly[2];
} PhoenixWaveQuad;

extern PhoenixWaveSlot g_BattleEffectSlots[];
extern MATRIX g_MagicPhoenixWaveMat;
extern PhoenixWaveQuad g_MagicPhoenixWaveQuads[32][16];
extern s32 g_MagicPhoenixWavePage;
extern u8 g_MagicPhoenixTim[];

extern void MagicPhoenixSetWaveHeight(s32 head, s32 len, s32 amp);

void MagicPhoenixWaveTick(void) {
    PhoenixWaveSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 i;
    s32 j;
    long p;
    long flag;

    if (frame >= 20) {
        s32 orig = frame;
        frame -= 20;
        if (frame < 24) {
            MagicPhoenixSetWaveHeight(frame * 2, 20, -(150 + (-(frame * 150)) / 24));
        } else if (frame == 24) {
            slot->frame = orig + 1;
            return;
        } else {
            BattleSetLoadTimToVram(g_MagicPhoenixTim, 0, 0, 0);
            slot->state = -1;
            return;
        }
    }

    SetRotMatrix(&g_MagicPhoenixWaveMat);
    SetTransMatrix(&g_MagicPhoenixWaveMat);

    for (i = 0; i < 32; i++) {
        for (j = 0; j < 16; j++) {
            PhoenixWaveQuad* q = &g_MagicPhoenixWaveQuads[i][j];
            POLY_FT4* poly = &q->poly[g_MagicPhoenixWavePage];
            RotAverage4(
                q->v[0], q->v[1], q->v[2], q->v[3],
                (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2, (long*)&poly->x3,
                &p, &flag
            );
        }
    }

    AddPrims(
        &g_cDb->ot[4098],
        &g_MagicPhoenixWaveQuads[0][0].poly[g_MagicPhoenixWavePage],
        &g_MagicPhoenixWaveQuads[31][15].poly[g_MagicPhoenixWavePage]
    );

    g_MagicPhoenixWavePage ^= 1;

    if (g_BattlePaused == 0) {
        slot->frame++;
    }
}
