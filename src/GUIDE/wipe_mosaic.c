//! PSYQ=3.5 O=1 G=8 COMM=true
#include "wipe.h"

// The picture of the page as a mosaic of tiles that turn in space.

typedef struct {
    POLY_FT4 poly;
    s16 x[4], y[4];
    s16 startX[4], startY[4];
    s16 unknown48, unknown4A;
    u8 unknown4C[12];
} WipeTile;

s16 g_WipeColumns, g_WipeRows;
WipeTile* g_Wipe3D;
s16 g_WipeAngleX, g_WipeAngleY, g_WipeAngleZ;
extern VECTOR g_WipeTranslation;
extern s32 g_DepthBits;

void GuideSortPrimitive(void* primitive, GsOT* table, u16 depth);
void GuideResetWipeView(void);
void GuideSetWipeQuad(SVECTOR* v, s32 left, s32 top, s32 right, s32 bottom);

void GuideInitMosaic(s32 width, s32 height) {
    WipeTile* tile;
    s16 buffer, row, column;
    s16 left, top, u, v;

    if (g_WipeState == WIPE_NONE) {
        printf("3D WipeBuff Init\n");
        g_Wipe3D = malloc(0xA500);
        if (!g_Wipe3D) {
            printf("...ERROR!\n");
            g_WipeState = WIPE_NONE;
            return;
        }
        g_WipeState = 0;
    }
    g_WipeColumns = 512 / width;
    g_WipeRows = 240 / height;
    tile = g_Wipe3D;
    for (buffer = 0; buffer < 2; buffer++) {
        for (row = 0; row < g_WipeRows; row++) {
            for (column = 0; column < g_WipeColumns; column++) {
                SetPolyFT4(&tile->poly);
                SetShadeTex(&tile->poly, 1);
                setRGB0(&tile->poly, 128, 128, 128);
                tile->poly.tpage = GetTPage(2, 0, (s16)(column * width / 128) * 128 + 512, buffer * 256);
                left = column * width - 256;
                top = row * height - 120;
                tile->x[0] = left;
                tile->y[0] = top;
                tile->x[1] = left + width;
                tile->y[1] = top;
                tile->x[2] = left;
                tile->y[2] = top + height;
                tile->x[3] = left + width;
                tile->y[3] = top + height;
                tile->startX[0] = left;
                tile->startY[0] = top;
                tile->startX[1] = left + width;
                tile->startY[1] = top;
                tile->startX[2] = left;
                tile->startY[2] = top + height;
                tile->startX[3] = left + width;
                tile->startY[3] = top + height;
                tile->unknown48 = tile->unknown4A = 0;
                u = column * width % 128;
                v = row * height;
                setUV4(&tile->poly, u, v, u + width, v, u, v + height, u + width, v + height);
                tile++;
            }
        }
    }
    GuideResetWipeView();
}

void GuideDrawMosaic(s16 buffer) {
    WipeTile* tile;
    SVECTOR corners[4];
    s32 depth, flags;
    s16 row, column;

    if (g_WipeState == WIPE_NONE) {
        return;
    }
    tile = g_Wipe3D + g_WipeRows * g_WipeColumns * buffer;
    for (row = 0; row < g_WipeRows; row++) {
        for (column = 0; column < g_WipeColumns; column++) {
            if (!g_WipeAngleX && !g_WipeAngleY && !g_WipeAngleZ && !g_WipeTranslation.vx && !g_WipeTranslation.vy &&
                g_WipeTranslation.vz == 512) {
                tile->poly.x0 = tile->x[0];
                tile->poly.x1 = tile->x[1];
                tile->poly.x2 = tile->x[2];
                tile->poly.x3 = tile->x[3];
                tile->poly.y0 = tile->y[0];
                tile->poly.y1 = tile->y[1];
                tile->poly.y2 = tile->y[2];
                tile->poly.y3 = tile->y[3];
            } else {
                GuideSetWipeQuad(corners, tile->x[0], tile->y[0], tile->x[3], tile->y[3]);
                RotAverage4(&corners[0], &corners[1], &corners[2], &corners[3], (long*)&tile->poly.x0,
                            (long*)&tile->poly.x1, (long*)&tile->poly.x2, (long*)&tile->poly.x3, &depth, &flags);
            }
            GuideSortPrimitive(&tile->poly, &g_OrderingTables[g_Buffer], 1 << (g_DepthBits - 1));
            tile++;
        }
    }
}
