//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

extern ModelRenderDesc g_MagicBeam;
extern MATRIX g_MagicBeamPlace;
extern MATRIX* g_MagicBeamMatrix;
extern ModelRenderDesc g_MagicBeamEnd;
extern MATRIX g_MagicBeamEndPlace;
extern MATRIX* g_MagicBeamEndMatrix;

void MagicDrawDome(s32 color, s32 radius);

void MagicUpdateDome(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 color;
    s32 radius;

    frame = effect->frame;
    if (frame < 25) {
        radius = 0xA00;
        frame = frame * 0x1000 / 25;
        color = frame * 255 >> 12;
        color = color | (color << 8) | (color << 16);
    } else if ((frame -= 25) < 10) {
        color = 0xFFFFFF;
        radius = 0xA00;
    } else if ((frame -= 10) < 30) {
        frame = frame * 0x1000 / 30;
        color = 0xFFFFFF;
        radius = (frame * 0x3E00 >> 12) + 0xA00;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    MagicDrawDome(color, radius);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawBeam(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    s32 frame;

    frame = effect->frame;
    if (frame < 40) {
        g_MagicBeam.uvOffset = (u32)(frame * 0x1000 / 40) >> 8;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    CompMatrix(&g_MagicView, &g_MagicBeamPlace, g_MagicBeamMatrix);
    SetRotMatrix(g_MagicBeamMatrix);
    SetTransMatrix(g_MagicBeamMatrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, &g_cDb->ot[4095], 0, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawBeamEnd(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;

    CompMatrix(&g_MagicView, &g_MagicBeamEndPlace, g_MagicBeamEndMatrix);
    SetRotMatrix(g_MagicBeamEndMatrix);
    SetTransMatrix(g_MagicBeamEndMatrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeamEnd, &g_cDb->ot[4095], 0, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= 30) {
            effect->startFrame = EFFECT_DONE;
        } else {
            RotMatrixY(-4, &g_MagicBeamEndPlace);
        }
    }
}
