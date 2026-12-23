//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "draw.h"

typedef union {
    u32 word;
    struct {
        s16 x, y;
    } pos;
    struct {
        u8 r, g, b, code;
    } rgb;
} SnowPacked;

// The first tile of a course has twice as many vertices in its first row.
// Puts the last row of the tile before it in the stitch buffers and adds the
// points between the vertices.
void SnoboSubdivideRow(SnowDrawWork* work) {
    s32 from;
    s32 to;
    u32 depth;
    u32 next;
    SnowPacked position0;
    SnowPacked position1;
    SnowPacked middle;
    SnowPacked color;
    SnowPacked color0;
    SnowPacked color1;

    to = 0;
    for (from = SNOW_TILE_VERTS - SNOW_ROW; from < SNOW_TILE_VERTS - 1; from++) {
        position0.word = work->sxy[from];
        position1.word = work->sxy[from + 1];
        work->stitchSxy[to] = position0.word;
        middle.pos.x = (u32)(position0.pos.x + position1.pos.x) >> 1;
        middle.pos.y = (u32)(position0.pos.y + position1.pos.y) >> 1;
        work->stitchSxy[to + 1] = middle.word;

        depth = work->sz[from];
        next = work->sz[from + 1];
        work->stitchSz[to] = depth;
        work->stitchSz[to + 1] = (depth + next) >> 1;

        color0.word = work->colors[from];
        color1.word = work->colors[from + 1];
        color.rgb.r = (color0.rgb.r + color1.rgb.r) >> 1;
        color.rgb.g = (color0.rgb.g + color1.rgb.g) >> 1;
        color.rgb.b = (color0.rgb.b + color1.rgb.b) >> 1;
        color.rgb.code = color0.rgb.code;
        work->stitchColors[to] = color0.word;
        work->stitchColors[to + 1] = color.word;
        to += 2;
    }
    work->stitchSxy[to] = work->sxy[from];
    work->stitchSz[to] = work->sz[from];
    work->stitchColors[to] = work->colors[from];
}
