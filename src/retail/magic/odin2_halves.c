//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 vx;
    s16 vy;
} MagicCorner;

extern POLY_FT4 g_MagicHalves[2][2]; // by frame
extern MagicCorner g_MagicHalfCorners[2][4];

// The picture of the target, cut in two along a line.
void MagicInitHalves(SVECTOR* pos, s32 slope) {
    s32 i;
    s32 j;
    s32 left;
    s32 right;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            g_MagicHalves[i][j].tag = 0x09000000;
            *(u32*)&g_MagicHalves[i][j].r0 = 0x2C808080;
            g_MagicHalves[i][j].tpage = 0x12C;
            g_MagicHalves[i][j].u0 = g_MagicHalves[i][j].u2 = 0;
            g_MagicHalves[i][j].u1 = g_MagicHalves[i][j].u3 = 0xFF;
        }
        left = (slope * -128) >> 12;
        right = (slope * 127) >> 12;
        g_MagicHalves[i][0].v0 = g_MagicHalves[i][0].v1 = 0;
        g_MagicHalves[i][0].v2 = g_MagicHalves[i][1].v0 = left - 128;
        g_MagicHalves[i][0].v3 = g_MagicHalves[i][1].v1 = right - 128;
        g_MagicHalves[i][1].v2 = g_MagicHalves[i][1].v3 = 0xFF;
    }
    g_MagicHalfCorners[0][0].vx = g_MagicHalfCorners[0][2].vx = g_MagicHalfCorners[1][0].vx =
        g_MagicHalfCorners[1][2].vx = pos->vx - 128;
    g_MagicHalfCorners[0][1].vx = g_MagicHalfCorners[0][3].vx = g_MagicHalfCorners[1][1].vx =
        g_MagicHalfCorners[1][3].vx = pos->vx + 127;
    g_MagicHalfCorners[0][0].vy = g_MagicHalfCorners[0][1].vy = pos->vy - 128;
    g_MagicHalfCorners[0][2].vy = g_MagicHalfCorners[1][0].vy = pos->vy + left;
    g_MagicHalfCorners[0][3].vy = g_MagicHalfCorners[1][1].vy = pos->vy + right;
    g_MagicHalfCorners[1][2].vy = g_MagicHalfCorners[1][3].vy = pos->vy + 127;
}

// Slides a half along the cut.
void MagicMoveHalf(s32 offset, s32 slope, s32 frame, s32 half) {
    if (slope < 0) {
        offset = -offset;
    }
    g_MagicHalves[frame][half].x0 = g_MagicHalves[frame][half].x2 = g_MagicHalfCorners[half][0].vx + offset;
    g_MagicHalves[frame][half].x1 = g_MagicHalves[frame][half].x3 = g_MagicHalfCorners[half][1].vx + offset;
    g_MagicHalves[frame][half].y0 = g_MagicHalfCorners[half][0].vy + ((slope * offset) >> 12);
    g_MagicHalves[frame][half].y1 = g_MagicHalfCorners[half][1].vy + ((slope * offset) >> 12);
    g_MagicHalves[frame][half].y2 = g_MagicHalfCorners[half][2].vy + ((slope * offset) >> 12);
    g_MagicHalves[frame][half].y3 = g_MagicHalfCorners[half][3].vy + ((slope * offset) >> 12);
}
