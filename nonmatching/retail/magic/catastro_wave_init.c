//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"
#include <psxsdk/inline_o.h>

#define WAVE_COLUMNS 32
#define WAVE_ROWS 16
#define WAVE_STEP 768
#define PUSH_RANGE 2000
#define PUSH_HEIGHT 500
#define CLIP_FLAGS 0x60000
#define GREY_GT4 ((0x3C << 24) | 0x808080)

typedef struct {
    SVECTOR* corners[4];
    POLY_GT4 prims[2]; // one for each display buffer
} MagicWaveTile;

typedef struct {
    MATRIX view;
    s32 pad20[3];
    s32 flag;
} MagicWaveWork;

extern MATRIX g_MagicWavePlace;
extern MagicWaveWork* g_MagicWaveWork; // in the scratchpad
extern s32 g_MagicWaveBuffer;
extern SVECTOR g_MagicWavePos;
extern s32 g_MagicWaveZ;
extern SVECTOR g_MagicWavePoints[WAVE_COLUMNS + 1][WAVE_ROWS + 1];
extern MagicWaveTile g_MagicWaveTiles[WAVE_COLUMNS][WAVE_ROWS];

void MagicRenderCatastroStage(SVECTOR* pos, RECT* rect);

// Takes the picture of the stage and lays it on a flat grid.
void MagicInitWave(SVECTOR* pos, RECT* screen) {
    MagicWaveTile* tile;
    POLY_GT4* poly;
    s32 i;
    s32 j;
    s32 k;

    pos->vy = ReadGeomScreen() * 24;
    MagicRenderCatastroStage(pos, screen);
    for (i = 0; i < WAVE_COLUMNS; i++) {
        for (j = 0; j < WAVE_ROWS; j++) {
            tile = &g_MagicWaveTiles[i][j];
            tile->corners[0] = &g_MagicWavePoints[i][j];
            tile->corners[1] = &g_MagicWavePoints[i][j + 1];
            tile->corners[2] = &g_MagicWavePoints[i + 1][j];
            tile->corners[3] = &g_MagicWavePoints[i + 1][j + 1];
            for (k = 0; k < 2; k++) {
                poly = &tile->prims[k];
                poly->tag = 12 << 24;
                *(u32*)&poly->r0 = *(u32*)&poly->r1 = *(u32*)&poly->r2 = *(u32*)&poly->r3 = GREY_GT4;
                poly->u0 = poly->u2 = j * 8;
                poly->u1 = poly->u3 = j * 8 + 8 - (j >= WAVE_ROWS - 1);
                poly->v0 = poly->v1 = i * 8;
                poly->v2 = poly->v3 = i * 8 + 8 - (i >= WAVE_COLUMNS - 1);
                poly->tpage = 0x14E;
            }
        }
    }
    for (i = 0; i < WAVE_COLUMNS + 1; i++) {
        for (j = 0; j < WAVE_ROWS + 1; j++) {
            g_MagicWavePoints[i][j].vz = (j - WAVE_ROWS / 2) * WAVE_STEP;
            g_MagicWavePoints[i][j].vx = (i - WAVE_COLUMNS / 2) * WAVE_STEP;
            g_MagicWavePoints[i][j].vy = 0;
        }
    }
}
