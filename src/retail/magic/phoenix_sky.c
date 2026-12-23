//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"

#define SKY_RINGS 32
#define SKY_SIDES 16
#define SKY_CENTER 96

typedef struct {
    SVECTOR* corners[4];
    POLY_FT4 prims[2]; // one for each display buffer
} MagicSkyTile;

extern u_long g_MagicTextures[];
extern s32 g_MagicSkyBuffer;
extern SVECTOR g_MagicPhoenixGrid[SKY_RINGS + 1][SKY_SIDES];
extern MagicSkyTile g_MagicSkyTiles[SKY_RINGS][SKY_SIDES];

// The picture of the stage on a disc of rings, so that waves can run over it.
void MagicBuildSky(void) {
    MagicSkyTile* tile;
    POLY_FT4* poly;
    s32 i;
    s32 j;
    s32 k;
    s32 radius;
    s32 outer;
    s32 next;
    s32 angle;
    s32 nextAngle;

    for (i = 0; i < SKY_RINGS; i++) {
        radius = i * 3;
        outer = radius + 3;
        if (outer >= SKY_CENTER) {
            outer = SKY_CENTER - 1;
        }
        for (j = 0; j < SKY_SIDES; j++) {
            next = j + 1;
            tile = &g_MagicSkyTiles[i][j];
            tile->corners[0] = &g_MagicPhoenixGrid[i][j];
            tile->corners[1] = &g_MagicPhoenixGrid[i][next % SKY_SIDES];
            tile->corners[2] = &g_MagicPhoenixGrid[i + 1][j];
            tile->corners[3] = &g_MagicPhoenixGrid[i + 1][next % SKY_SIDES];
            nextAngle = next << 8;
            angle = j << 8;
            for (k = 0; k < 2; k++) {
                tile->prims[k].tag = 9 << 24;
                *(u32*)&tile->prims[k].r0 = 0x2C808080;
                tile->prims[k].u0 = (radius * rsin(angle) >> 12) + SKY_CENTER;
                tile->prims[k].v0 = (radius * rcos(angle) >> 12) + SKY_CENTER;
                tile->prims[k].u1 = (radius * rsin(nextAngle) >> 12) + SKY_CENTER;
                tile->prims[k].v1 = (radius * rcos(nextAngle) >> 12) + SKY_CENTER;
                tile->prims[k].u2 = (outer * rsin(angle) >> 12) + SKY_CENTER;
                tile->prims[k].v2 = (outer * rcos(angle) >> 12) + SKY_CENTER;
                tile->prims[k].u3 = (outer * rsin(nextAngle) >> 12) + SKY_CENTER;
                tile->prims[k].v3 = (outer * rcos(nextAngle) >> 12) + SKY_CENTER;
                tile->prims[k].tpage = 0x14C;
                if (i != 0 || j != 0) {
                    CatPrim(&tile[-1].prims[k], &tile->prims[k]);
                }
            }
        }
    }
    for (i = 0; i < SKY_RINGS + 1; i++) {
        radius = i < SKY_RINGS ? i * 72 : 2280;
        for (j = 0; j < SKY_SIDES; j++) {
            angle = j << 8;
            g_MagicPhoenixGrid[i][j].vx = radius * rsin(angle) >> 12;
            g_MagicPhoenixGrid[i][j].vy = 0;
            g_MagicPhoenixGrid[i][j].vz = -radius * rcos(angle) >> 12;
        }
    }
}

void MagicPhoenixSetWaveHeight(s32 head, s32 len, s32 amp) {
    s32 i;
    s32 j;
    s32 y;

    for (i = 0; i < SKY_RINGS + 1; i++) {
        y = 0;
        if (i <= head && head - i < len) {
            y = (((head - i) & 7) == 0) ? amp : 0;
        }
        for (j = SKY_SIDES - 1; j >= 0; j--) {
            g_MagicPhoenixGrid[i][j].vy = y;
        }
    }
}

void MagicDrawSky(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MagicSkyTile* tile;
    POLY_FT4* poly;
    s32 frame;
    s32 i;
    s32 j;
    long depth;
    long flag;

    frame = effect->frame;
    if (frame >= 20) {
        frame -= 20;
        if (frame < 24) {
            MagicPhoenixSetWaveHeight(frame * 2, 20, -(-(frame * 150) / 24 + 150));
        } else if (frame == 24) {
            effect->frame++;
            return;
        } else {
            BattleSetLoadTimToVram(g_MagicTextures, 0, 0, 0);
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    for (i = 0; i < SKY_RINGS; i++) {
        for (j = 0; j < SKY_SIDES; j++) {
            tile = &g_MagicSkyTiles[i][j];
            poly = &tile->prims[g_MagicSkyBuffer];
            RotAverage4(tile->corners[0], tile->corners[1], tile->corners[2], tile->corners[3], (long*)&poly->x0,
                        (long*)&poly->x1, (long*)&poly->x2, (long*)&poly->x3, &depth, &flag);
        }
    }
    AddPrims(g_cDb->otShadow, &g_MagicSkyTiles[0][0].prims[g_MagicSkyBuffer],
             &g_MagicSkyTiles[SKY_RINGS - 1][SKY_SIDES - 1].prims[g_MagicSkyBuffer]);
    g_MagicSkyBuffer ^= 1;
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
