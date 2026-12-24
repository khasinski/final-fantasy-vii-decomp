//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"
#include "effect_prims.h"

extern ModelRenderDesc g_MagicPlanetDesc;
extern ModelRenderDesc g_MagicStarsDesc;
extern MATRIX g_MagicStarsMatrix;
extern MATRIX g_MagicPlanetMatrix;
extern Vahamut2ModelWork* g_MagicPlanetWork;

extern TILE g_MagicSkyTiles[2];
extern POLY_G4 g_MagicSkyUpper[2];
extern POLY_G4 g_MagicSkyLower[2];
extern CVECTOR g_MagicSkyColor;
extern CVECTOR g_MagicHorizonColor;
extern s32 g_MagicSkyPage;
extern SVECTOR g_MagicHorizonPoint;
extern SVECTOR g_MagicSkyTopPoint;
extern SVECTOR g_MagicSkyBottomPoint;
extern Vahamut2SkyWork* g_MagicSkyWork;

#define COLOR_WORD(color) (*(u32*)&(color))

// Darkens the sky of this page by three quarters of the fade.
#define FADE_SKY(fade)                                                                                                 \
    fade = (fade * 0xC00) >> 12;                                                                                       \
    SetFarColor(0, 0, 0);                                                                                              \
    DpqColor(&g_MagicSkyColor, fade, (CVECTOR*)&sky);                                                                  \
    DpqColor(&g_MagicHorizonColor, fade, (CVECTOR*)&horizon);                                                          \
    COLOR_WORD(g_MagicSkyTiles[g_MagicSkyPage].r0) = (sky & 0xFFFFFF) | (PRIM_TILE << 24);                             \
    COLOR_WORD(g_MagicSkyUpper[g_MagicSkyPage].r2) = COLOR_WORD(g_MagicSkyUpper[g_MagicSkyPage].r3) =                  \
        COLOR_WORD(g_MagicSkyLower[g_MagicSkyPage].r0) = COLOR_WORD(g_MagicSkyLower[g_MagicSkyPage].r1) =              \
            (horizon & 0xFFFFFF) | ((PRIM_POLY_G4 | PRIM_TRANS) << 24)

// The planet drifts by in front of the stars, and darkens at the end.
void MagicDrawPlanet(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 t;

    if (effect->frame == 0) {
        g_MagicPlanetWork->rotation.vx = 0;
        g_MagicPlanetWork->rotation.vy = 0x400;
        g_MagicPlanetWork->rotation.vz = 0;
        RotMatrixYXZ(&g_MagicPlanetWork->rotation, &g_MagicPlanetMatrix);
        g_MagicPlanetMatrix.t[0] = 1000;
        g_MagicPlanetMatrix.t[1] = 5000;
        g_MagicPlanetMatrix.t[2] = 0;
        g_MagicPlanetWork->scale.vx = g_MagicPlanetWork->scale.vy = g_MagicPlanetWork->scale.vz = 0x3800;
        ScaleMatrix(&g_MagicPlanetMatrix, &g_MagicPlanetWork->scale);
    }

    frame = effect->frame;
    if (frame < 218) {
        g_MagicPlanetDesc.color = 0;
    } else {
        frame -= 218;
        if (frame < 42) {
            t = (frame << 12) / 42;
            g_MagicPlanetDesc.color = (t * 0xC00) >> 12;
        } else {
            frame -= 42;
            if (frame < 0) { // never: the part that lights it up again has no frames
                t = 0x1000 - (frame << 12) / 42;
                g_MagicPlanetDesc.color = (t * 0xC00) >> 12;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }

    CompMatrix(&g_MagicView, &g_MagicPlanetMatrix, &g_MagicPlanetWork->matrix);
    SetRotMatrix(&g_MagicPlanetWork->matrix);
    SetTransMatrix(&g_MagicPlanetWork->matrix);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicPlanetDesc, &g_cDb->ot[0xFFE], 0, g_BattlePrim);

    CompMatrix(&g_MagicView, &g_MagicStarsMatrix, &g_MagicPlanetWork->matrix);
    SetRotMatrix(&g_MagicPlanetWork->matrix);
    SetTransMatrix(&g_MagicPlanetWork->matrix);
    BattleAddDrawModePrim((u_long*)&g_cDb->ot[0xFFD], BLEND_ADD);
    g_BattlePrim = BattleModelAddPrims(&g_MagicStarsDesc, &g_cDb->ot[0xFFD], 0, g_BattlePrim);
    BattleAddDrawModePrim((u_long*)&g_cDb->ot[0xFFD], BLEND_SUBTRACT);

    if (!g_BattlePaused) {
        effect->frame++;
        t = (effect->frame << 12) / 260;
        g_MagicPlanetMatrix.t[0] = (-(t * 2000) >> 12) + 1000;
        g_MagicPlanetMatrix.t[1] = 5000;
        g_MagicPlanetMatrix.t[2] = 0;
    }
}

// The sky behind the planet: a tile, and a gradient on both sides of the horizon.
void MagicDrawSky(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t;
    u32 sky;
    u32 horizon;
    s32 i;

    if (frame >= 218) {
        frame -= 218;
        if (frame < 42) {
            t = (frame << 12) / 42;
            FADE_SKY(t);
        } else {
            frame -= 42;
            if (frame < 15) {
                t = 0x1000 - (frame << 12) / 15;
                FADE_SKY(t);
            } else {
                frame -= 15;
                if (frame < 95) {
                    if (frame == 0) {
                        for (i = 0; i < 2; i++) {
                            COLOR_WORD(g_MagicSkyTiles[i].r0) = COLOR_WORD(g_MagicSkyColor) | (PRIM_TILE << 24);
                            COLOR_WORD(g_MagicSkyUpper[i].r2) = COLOR_WORD(g_MagicSkyUpper[i].r3) =
                                COLOR_WORD(g_MagicSkyLower[i].r0) = COLOR_WORD(g_MagicSkyLower[i].r1) =
                                    COLOR_WORD(g_MagicHorizonColor) | ((PRIM_POLY_G4 | PRIM_TRANS) << 24);
                        }
                    }
                } else {
                    effect->startFrame = EFFECT_DONE;
                    return;
                }
            }
        }
    }

    AddPrim(&g_cDb->ot[0xFFF], &g_MagicSkyTiles[g_MagicSkyPage]);
    g_MagicSkyWork->matrix = g_MagicView;
    BattleMatrixOrthonormalize(&g_MagicSkyWork->matrix);
    g_MagicSkyWork->scale.vx = g_MagicSkyWork->scale.vy = g_MagicSkyWork->scale.vz = 0x3800;
    ScaleMatrix(&g_MagicSkyWork->matrix, &g_MagicSkyWork->scale);
    SetRotMatrix(&g_MagicSkyWork->matrix);
    SetTransMatrix(&g_MagicSkyWork->matrix);
    RotTransPers3(&g_MagicHorizonPoint, &g_MagicSkyTopPoint, &g_MagicSkyBottomPoint,
                  (long*)&g_MagicSkyWork->xy[0], (long*)&g_MagicSkyWork->xy[1], (long*)&g_MagicSkyWork->xy[2],
                  &g_MagicSkyWork->depth, &g_MagicSkyWork->flag);
    g_MagicSkyUpper[g_MagicSkyPage].y0 = g_MagicSkyUpper[g_MagicSkyPage].y1 = g_MagicSkyWork->xy[1].vy;
    g_MagicSkyUpper[g_MagicSkyPage].y2 = g_MagicSkyUpper[g_MagicSkyPage].y3 = g_MagicSkyWork->xy[0].vy;
    g_MagicSkyLower[g_MagicSkyPage].y0 = g_MagicSkyLower[g_MagicSkyPage].y1 = g_MagicSkyWork->xy[0].vy;
    g_MagicSkyLower[g_MagicSkyPage].y2 = g_MagicSkyLower[g_MagicSkyPage].y3 = g_MagicSkyWork->xy[2].vy;
    AddPrim(&g_cDb->ot[0xFFC], &g_MagicSkyUpper[g_MagicSkyPage]);
    AddPrim(&g_cDb->ot[0xFFC], &g_MagicSkyLower[g_MagicSkyPage]);
    g_MagicSkyPage ^= 1;
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
