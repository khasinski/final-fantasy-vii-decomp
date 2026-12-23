//! PSYQ=3.3 CC1=2.6.3
#include "vahamut2.h"

#define FLARE_OT_LEN 0x440

extern ModelRenderDesc g_MagicFlareGlowDesc;
extern ModelRenderDesc g_MagicFlareCoreDesc;
extern s32 g_MagicFlarePage;
extern TILE g_MagicFlareTiles[2];
extern Vahamut2ModelWork* g_MagicFlareWork;
extern u_long g_MagicFlareOt[2][FLARE_OT_LEN];

#define DRAW_FLARE(desc, first)                                                                                        \
    g_BattlePrim = BattleModelAddPrims(&desc, &g_MagicFlareOt[g_MagicFlarePage][first], 10, g_BattlePrim)

// Two flares fly apart, mirrored. They have ordering tables of their own behind everything else, over a tile
// that covers the middle of the screen and later all of it.
void MagicDrawFlares(void) {
    Vahamut2Effect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t;

    if (frame < 0) {
        g_MagicFlareGlowDesc.color = 0x1000;
    } else if (frame < 30) {
        t = (frame << 12) / 30;
        g_MagicFlareGlowDesc.color = 0x1000 - t;
    } else {
        frame -= 30;
        if (frame < 55) {
            g_MagicFlareGlowDesc.color = 0;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }

    frame = effect->frame;
    if (frame < 0) {
        g_MagicFlareCoreDesc.color = 0x1000;
    } else if (frame < 30) {
        t = (frame << 12) / 30;
        g_MagicFlareCoreDesc.color = 0x1000 - t;
    } else {
        g_MagicFlareCoreDesc.color = 0;
    }

    if (effect->frame == 15) {
        g_MagicFlareTiles[0].x0 = g_MagicFlareTiles[1].x0 = 0;
        g_MagicFlareTiles[0].w = g_MagicFlareTiles[1].w = 320;
    }
    effect->pos.vx = ((MagicEaseCamera((effect->frame << 12) / 85, 0x1C0) * 20400) >> 12) + 9600;
    ClearOTagR(g_MagicFlareOt[g_MagicFlarePage], FLARE_OT_LEN);
    SetFarColor(0, 0, 0);

    g_MagicFlareWork->rotation.vx = g_MagicFlareWork->rotation.vy = 0;
    g_MagicFlareWork->rotation.vz = effect->frame * 24;
    RotMatrixYXZ(&g_MagicFlareWork->rotation, &g_MagicFlareWork->matrix);
    PLACE_MODEL(g_MagicFlareWork, effect->pos.vx, effect->pos.vy, effect->pos.vz, effect->scale);
    DRAW_FLARE(g_MagicFlareGlowDesc, 0x40);
    g_MagicFlareWork->rotation.vz = -g_MagicFlareWork->rotation.vz;
    RotMatrixYXZ(&g_MagicFlareWork->rotation, &g_MagicFlareWork->matrix);
    PLACE_MODEL(g_MagicFlareWork, -effect->pos.vx, effect->pos.vy, effect->pos.vz, effect->scale);
    DRAW_FLARE(g_MagicFlareGlowDesc, 0x40);

    g_MagicFlareWork->rotation.vz = effect->frame * 64;
    RotMatrixYXZ(&g_MagicFlareWork->rotation, &g_MagicFlareWork->matrix);
    PLACE_MODEL(g_MagicFlareWork, effect->pos.vx, effect->pos.vy, effect->pos.vz, 0x2000);
    DRAW_FLARE(g_MagicFlareCoreDesc, 0);
    g_MagicFlareWork->rotation.vz = -g_MagicFlareWork->rotation.vz;
    RotMatrixYXZ(&g_MagicFlareWork->rotation, &g_MagicFlareWork->matrix);
    PLACE_MODEL(g_MagicFlareWork, -effect->pos.vx, effect->pos.vy, effect->pos.vz, 0x2000);
    DRAW_FLARE(g_MagicFlareCoreDesc, 0);

    AddPrims(&g_cDb->ot[0xFFE], &g_MagicFlareOt[g_MagicFlarePage][FLARE_OT_LEN - 1], g_MagicFlareOt[g_MagicFlarePage]);
    AddPrim(&g_cDb->ot[0xFFF], &g_MagicFlareTiles[g_MagicFlarePage]);
    g_MagicFlarePage ^= 1;
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
