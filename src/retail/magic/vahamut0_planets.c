//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0PlanetEffect;

extern Vahamut0PlanetEffect g_BattleEffectSlots[];

void MagicDrawPlanetA(void) {
    Vahamut0PlanetEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* mat = MagicSetBillboardAt(&g_MagicPlanetAPos, 0x2800, 0);
    s32 frame = slot->frame;
    s32 t;

    if (frame < 30) {
        t = MagicEaseZero((frame << 12) / 30, 0x180);
        mat->t[0] += -400 + (-(t * 500) >> 12);
        mat->t[1] += -500 + (-(t * 700) >> 12);
    } else {
        frame -= 30;
        if (frame < 80) {
            mat->t[0] -= 900;
            mat->t[1] -= 1200;
        } else {
            slot->state = -1;
            return;
        }
    }

    SetRotMatrix(mat);
    SetTransMatrix(mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicPlanetAModel, &g_cDb->ot[0xFFC], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}

void MagicDrawPlanetB(void) {
    Vahamut0PlanetEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* mat = MagicSetBillboardAt(&g_MagicPlanetBPos, 0x3000, 0);
    s32 frame = slot->frame;
    s32 t;

    if (frame < 60) {
        t = MagicEaseZero((frame << 12) / 60, 0x180);
        mat->t[0] += -1200 + (-(t * 1250) >> 12);
        mat->t[1] += -3000 + (-(t * 1500) >> 12);
    } else {
        frame -= 60;
        if (frame < 44) {
            mat->t[0] -= 2450;
            mat->t[1] -= 4500;
        } else {
            slot->state = -1;
            return;
        }
    }

    SetRotMatrix(mat);
    SetTransMatrix(mat);
    g_BattlePrim = BattleModelAddPrims(&g_MagicPlanetBModel, &g_cDb->ot[0xFFC], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
