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

// The lens flares that spread from the third planet and fade.
void MagicDrawPlanetC(void) {
    Vahamut0PlanetEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 fade;
    s32 spread;
    s32 dirX;
    s32 dirY;
    MATRIX* mat;
    s32 offset;
    s32 i;

    if (frame < 3) {
        fade = 0;
        spread = (frame << 12) / 3;
    } else {
        frame -= 3;
        if (frame < 22) {
            spread = 0x1000;
            fade = (frame << 12) / 22;
        } else {
            slot->state = -1;
            return;
        }
    }

    SetFarColor(0, 0, 0);
    DpqColor(&g_MagicLensFlareColor, fade, &g_MagicLensFlareSprite.color);
    mat = MagicSetBillboardAt(&g_MagicLensFlarePos, 0x2000, 0);
    g_MagicLensFlareWork->t[2] = mat->t[2];
    dirX = rsin(0x280);
    dirY = rcos(0x280);
    for (i = 0; i < 5; i++) {
        offset = mat->t[0];
        offset += -1700 + ((((g_MagicLensFlares[i].distance * dirX) >> 12) * spread) >> 12);
        g_MagicLensFlareWork->t[0] = offset;
        offset = mat->t[1];
        offset += -4500 + ((((g_MagicLensFlares[i].distance * dirY) >> 12) * spread) >> 12);
        g_MagicLensFlareWork->t[1] = offset;
        SetTransMatrix(g_MagicLensFlareWork);
        g_MagicLensFlareSprite.frames = g_MagicLensFlareAnims[g_MagicLensFlares[i].anim - 1];
        g_BattlePrim = BattleSpriteAnimAdd(&g_MagicLensFlareSprite, &g_cDb->otFront[1], 0, g_BattlePrim);
    }
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
