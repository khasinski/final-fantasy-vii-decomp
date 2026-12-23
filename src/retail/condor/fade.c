//! PSYQ=3.3
#include "condor.h"

// The light of the map and the colors of the units.

// The current buffer is done. When both are, the next phase becomes the current one.
static inline void CondorEndFade(void) {
    if (g_CondorBufIdx == 0) {
        g_CondorBufDirty0 = 0;
    } else {
        g_CondorBufDirty1 = 0;
    }
    if ((g_CondorBufDirty0 | g_CondorBufDirty1) == 0) {
        g_CondorPhase = g_CondorNextPhase;
        g_CondorNextPhase = 0;
    }
}

void CondorStartDarkFade(void) {
    if (g_CondorBuffers[g_CondorBufIdx].tiles[0].r0 < 81) {
        g_CondorPhase = CONDOR_LIGHT_PAUSE;
    } else {
        g_CondorPhase = CONDOR_LIGHT_FULL;
    }
    CondorStartPhase(CONDOR_LIGHT_MENU);
}

// Goes to the darkness behind a menu, from the full light or from the deeper darkness.
void CondorStepDarkFade(void) {
    SPRT_16* tile;
    s32 i;

    tile = g_CondorBuffers[g_CondorBufIdx].tiles;
    if (g_CondorPhase == CONDOR_LIGHT_FULL) {
        if (tile->r0 >= 81) {
            for (i = 0; i < CONDOR_TILES; i++) {
                tile->r0 -= 16;
                tile->g0 -= 16;
                tile->b0 -= 16;
                tile++;
            }
        } else {
            CondorEndFade();
        }
    }
    if (g_CondorPhase == CONDOR_LIGHT_PAUSE) {
        if (tile->r0 < 80) {
            for (i = 0; i < CONDOR_TILES; i++, tile++) {
                tile->r0 += 16;
                tile->g0 += 16;
                tile->b0 += 16;
            }
        } else {
            CondorEndFade();
        }
    }
    if (g_CondorPhase == CONDOR_LIGHT_MENU) {
        CondorEndFade();
    }
}

// Sets the colors of the units that changed, and changes the light of the map.
void CondorUpdateColorQueue(void) {
    s32 i;
    s32 j;
    s32 k;
    s32 count;
    s32 isBlue;
    CondorUnitTri* tri;
    CondorShapeTri* shape;
    POLY_G3* poly;
    u8 shade;
    s32 old;
    SPRT_16* tile;

    if (g_CondorColorQueueCount != 0) {
        for (i = 0; i < g_CondorColorQueueCount; i++) {
            tri = g_CondorColorQueue[i].tris;
            count = g_CondorColorQueue[i].count;
            shape = g_CondorColorQueue[i].shape;
            isBlue = count & 0x8000;
            count &= 0x7FFF;
            if (!isBlue) {
                for (j = 0; j < count; j++, tri++, shape++) {
                    poly = &tri->polys[g_CondorBufIdx];
                    poly->r0 = shape->r0;
                    poly->g0 = shape->g0;
                    poly->b0 = shape->b0;
                    poly->r1 = shape->r1;
                    poly->g1 = shape->g1;
                    poly->b1 = shape->b1;
                    poly->r2 = shape->r2;
                    poly->g2 = shape->g2;
                    poly->b2 = shape->b2;
                }
            } else {
                for (j = 0; j < count; j++) {
                    poly = &tri->polys[g_CondorBufIdx];
                    CONDOR_BLUE_SHADE(poly->r0, poly->g0, poly->b0, shape->r0, shape->g0, shape->b0);
                    CONDOR_BLUE_SHADE(poly->r1, poly->g1, poly->b1, shape->r1, shape->g1, shape->b1);
                    CONDOR_BLUE_SHADE(poly->r2, poly->g2, poly->b2, shape->r2, shape->g2, shape->b2);
                    tri++;
                    shape++;
                }
            }
        }
        g_CondorColorQueueCount = 0;
    }

    switch (g_CondorNextPhase) {
    case CONDOR_LIGHT_FULL:
        tile = g_CondorBuffers[g_CondorBufIdx].tiles;
        old = tile->r0;
        if (old < 128) {
            for (k = 0; k < CONDOR_TILES; k++, tile++) {
                tile->r0 += 16;
                tile->g0 += 16;
                tile->b0 += 16;
            }
        } else {
            CondorEndFade();
        }
        break;
    case CONDOR_LIGHT_MENU:
        CondorStepDarkFade();
        break;
    case CONDOR_LIGHT_PAUSE:
        tile = g_CondorBuffers[g_CondorBufIdx].tiles;
        if (tile->r0 > 48) {
            for (k = 0; k < CONDOR_TILES; k++, tile++) {
                tile->r0 -= 16;
                tile->g0 -= 16;
                tile->b0 -= 16;
            }
        } else {
            CondorEndFade();
        }
        break;
    }
}

void CondorPlaySound(s16 sound, s16 channel) {
    g_AkaoCmd.opcode = channel + 0x27;
    g_AkaoCmd.params[0] = 0x40;
    g_AkaoCmd.params[1] = sound;
    AkaoExec();
}
