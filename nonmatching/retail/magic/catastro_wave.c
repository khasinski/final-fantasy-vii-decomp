//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"

#define WAVE_COLUMNS 32
#define WAVE_ROWS 16
#define WAVE_STEP 768
#define PUSH_RANGE 2000
#define PUSH_HEIGHT 500

typedef struct {
    SVECTOR* corners[4];
    POLY_GT4 prims[2];
} MagicWaveTile;

extern s32 g_MagicWaveZ;
extern SVECTOR g_MagicWavePoints[WAVE_COLUMNS + 1][WAVE_ROWS + 1];
extern MagicWaveTile g_MagicWaveTiles[WAVE_COLUMNS][WAVE_ROWS];

// Not matching: far takes the saved register that belongs to an index of the points.
// Pushes the ground down around the beam and makes it darker there.
void MagicPushWave(SVECTOR* pos) {
    s32 x;
    s32 z;
    s32 left;
    s32 right;
    s32 near;
    s32 far;
    s32 dx;
    s32 dz;
    s32 amount;
    s32 height;
    s32 shade;
    s32 i;
    s32 j;

    x = pos->vx;
    z = pos->vz - g_MagicWaveZ;
    left = (x - PUSH_RANGE) / WAVE_STEP + WAVE_COLUMNS / 2;
    if (left <= 0) {
        left = 1;
    }
    right = (x + PUSH_RANGE) / WAVE_STEP + WAVE_COLUMNS / 2;
    if (right > WAVE_COLUMNS) {
        right = WAVE_COLUMNS;
    }
    near = (z - PUSH_RANGE) / WAVE_STEP + WAVE_ROWS / 2;
    if (near <= 0) {
        near = 1;
    }
    far = (z + PUSH_RANGE) / WAVE_STEP + WAVE_ROWS / 2;
    if (far > WAVE_ROWS) {
        far = WAVE_ROWS;
    }
    for (i = left; i < right; i++) {
        dx = (i - WAVE_COLUMNS / 2) * WAVE_STEP - x;
        for (j = near; j < far; j++) {
            dz = (j - WAVE_ROWS / 2) * WAVE_STEP - z;
            amount = SquareRoot0(dx * dx + dz * dz) * 0x1000 / PUSH_RANGE;
            amount = 0x1000 - amount * amount / 0x1000;
            height = amount * PUSH_HEIGHT >> 12;
            if (g_MagicWavePoints[i][j].vy < height) {
                shade = (-(amount * 96) >> 12) + 128;
                shade = shade | ((shade << 16) | ((shade << 8) | (0x3C << 24)));
                g_MagicWavePoints[i][j].vy = height;
                *(u32*)&g_MagicWaveTiles[i][j].prims[0].r0 = *(u32*)&g_MagicWaveTiles[i][j].prims[1].r0 =
                    *(u32*)&g_MagicWaveTiles[i][j - 1].prims[0].r1 = *(u32*)&g_MagicWaveTiles[i][j - 1].prims[1].r1 =
                        *(u32*)&g_MagicWaveTiles[i - 1][j].prims[0].r2 =
                            *(u32*)&g_MagicWaveTiles[i - 1][j].prims[1].r2 =
                                *(u32*)&g_MagicWaveTiles[i - 1][j - 1].prims[0].r3 =
                                    *(u32*)&g_MagicWaveTiles[i - 1][j - 1].prims[1].r3 = shade;
            }
        }
    }
}
