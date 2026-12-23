//! PSYQ=4.0 CC1=2.7.2 UNROLL=true
#include <game.h>
#include <libgte.h>
#include "../../../src/retail/chocobo/chocobo_retail.h"

typedef struct {
    s32 id;
    s32 place;
} ChocoboOrder;

extern SPRT g_ChocoboPlaceSprites[NUM_CHOCOBO];
extern SPRT g_ChocoboMountSprites[NUM_CHOCOBO];
extern s32 g_ChocoboMoodFrames[5];
extern s32 g_ChocoboFinishFrames[7];
extern SPRT g_ChocoboSkipSprites[2];
extern POLY_FT4 g_ChocoboManualSign;
extern POLY_FT4 g_ChocoboAutoSign;
extern s32 g_ChocoboPlaceY[NUM_CHOCOBO];

#define PRIM g_ChocoboCurBuf->prims[g_ChocoboPrimCount]
#define ADD_PRIM(layer)                         \
    addPrim(&g_ChocoboCurBuf->ot[layer], &PRIM); \
    g_ChocoboPrimCount++

// Draws the order of the racers, the sign of the control mode, the map of the course and the stamina gauge.
void ChocoboDrawHud(void) {
    ChocoboOrder order[NUM_CHOCOBO];
    ChocoboOrder swap;
    Chocobo* racer;
    u32 i;
    u32 j;
    s32 k;
    s16 pos;

    if (!(g_ChocoboPadState.frame & 15)) {
        for (i = 0; i < NUM_CHOCOBO; i++) {
            if (g_ChocoboRacers[i].finished) {
                order[i].place = g_ChocoboRacers[i].finishPlace;
            } else {
                order[i].place = g_ChocoboRacers[i].rank + 10;
            }
            order[i].id = i;
        }
        for (i = 0; i < NUM_CHOCOBO; i++) {
            for (j = 0; j < NUM_CHOCOBO - 1; j++) {
                if (order[j + 1].place < order[j].place) {
                    swap = order[j];
                    order[j] = order[j + 1];
                    order[j + 1] = swap;
                }
            }
        }
        for (i = 0; i < NUM_CHOCOBO; i++) {
            racer = &g_ChocoboRacers[order[i].id];
            if (g_ChocoboModeFlags.playerRacing) {
                g_ChocoboPlaceSprites[i].x0 = i * 40 + 8;
                g_ChocoboMountSprites[i].x0 = i * 40 + 16;
                g_ChocoboMountSprites[i].y0 = g_ChocoboPlaceY[i];
                g_ChocoboPlaceSprites[i].y0 = g_ChocoboPlaceY[i] + 22;
            } else {
                g_ChocoboPlaceSprites[i].x0 = i * 50 + 16;
                g_ChocoboMountSprites[i].x0 = i * 50 + 24;
                g_ChocoboMountSprites[i].y0 = g_ChocoboPlaceY[i] + 140;
                g_ChocoboPlaceSprites[i].y0 = g_ChocoboPlaceY[i] + 162;
            }
            g_ChocoboMountSprites[i].u0 = racer->mountModel * 24 + 48;
            g_ChocoboMountSprites[i].v0 = 199;
            g_ChocoboPlaceSprites[i].u0 =
                (racer->finished ? g_ChocoboFinishFrames[racer->finishPlace] : g_ChocoboMoodFrames[racer->animation]) * 32;
            g_ChocoboPlaceSprites[i].v0 = 223;
            g_ChocoboMountSprites[i].clut = getClut(624, 245);
            g_ChocoboPlaceSprites[i].clut = getClut(624, racer->mountModel + 250);
            g_ChocoboMountSprites[i].w = g_ChocoboMountSprites[i].h = 24;
            g_ChocoboPlaceSprites[i].w = g_ChocoboPlaceSprites[i].h = 32;
            *(u32*)&g_ChocoboMountSprites[i].r0 = 0x64808080;
            *(u32*)&g_ChocoboPlaceSprites[i].r0 = 0x64808080;
            setlen(&g_ChocoboMountSprites[i], 4);
            setlen(&g_ChocoboPlaceSprites[i], 4);
        }
    }
    if (g_ChocoboModeFlags.playerRacing) {
        if (g_ChocoboRacers[0].manualControl) {
            PRIM.ft4 = g_ChocoboManualSign;
        } else {
            PRIM.ft4 = g_ChocoboAutoSign;
        }
        ADD_PRIM(2);
    }
    for (k = 0; k < NUM_CHOCOBO; k++) {
        if (g_ChocoboCanSkip) {
            PRIM.sprt = g_ChocoboSkipSprites[0];
            if (g_ChocoboPadState.frame & 8) {
                PRIM.sprt.clut = 0x3CE7;
            } else {
                PRIM.sprt.clut = 0x3D27;
            }
            if (!g_ChocoboModeFlags.playerRacing) {
                PRIM.sprt.y0 += 140;
                PRIM.sprt.x0 += 8;
            }
            ADD_PRIM(3);
            PRIM.sprt = g_ChocoboSkipSprites[1];
            if (g_ChocoboPadState.frame & 8) {
                PRIM.sprt.clut = 0x3CE7;
            } else {
                PRIM.sprt.clut = 0x3D27;
            }
            if (!g_ChocoboModeFlags.playerRacing) {
                PRIM.sprt.y0 += 140;
                PRIM.sprt.x0 += 18;
            }
            ADD_PRIM(3);
        }
        if (g_ChocoboModeFlags.raceStarted) {
            PRIM.sprt = g_ChocoboMountSprites[k];
            ADD_PRIM(3);
            PRIM.sprt = g_ChocoboPlaceSprites[k];
            ADD_PRIM(3);
        }
        if (!g_ChocoboRacers[k].finished) {
            POLY_F4* marker = &g_ChocoboCurBuf->racerMarkers[k];

            pos = g_ChocoboRacers[k].pos.vx / 650;
            marker->x0 = marker->x2 = pos + 282;
            marker->x1 = marker->x3 = pos + 285;
            pos = g_ChocoboRacers[k].pos.vz / 610;
            marker->y0 = marker->y1 = pos + 40;
            marker->y2 = marker->y3 = pos + 43;
            if (k == g_ChocoboPadState.focusRacer && g_ChocoboPadState.frame & 8) {
                g_ChocoboCurBuf->racerMarkers[k].r0 = g_ChocoboIndicatorColors[k].r;
                g_ChocoboCurBuf->racerMarkers[k].g0 = g_ChocoboIndicatorColors[k].g;
                g_ChocoboCurBuf->racerMarkers[k].b0 = g_ChocoboIndicatorColors[k].b;
            } else {
                g_ChocoboCurBuf->racerMarkers[k].r0 = g_ChocoboIndicatorColors[k].r / 2;
                g_ChocoboCurBuf->racerMarkers[k].g0 = g_ChocoboIndicatorColors[k].g / 2;
                g_ChocoboCurBuf->racerMarkers[k].b0 = g_ChocoboIndicatorColors[k].b / 2;
            }
            if (k == g_ChocoboPadState.focusRacer) {
                addPrim(&g_ChocoboCurBuf->ot[1], &g_ChocoboCurBuf->racerMarkers[k]);
            } else {
                addPrim(&g_ChocoboCurBuf->ot[2], &g_ChocoboCurBuf->racerMarkers[k]);
            }
        }
    }
    addPrim(&g_ChocoboCurBuf->ot[3], &g_ChocoboCurBuf->gauge);
    if (g_ChocoboModeFlags.playerRacing) {
        if (g_ChocoboRacers[0].startDelay && g_ChocoboPadState.frame & 4) {
            g_ChocoboCurBuf->gaugeFrame.clut = 0x3CA7;
        } else {
            g_ChocoboCurBuf->gaugeFrame.clut = 0x2064;
        }
        addPrim(&g_ChocoboCurBuf->ot[2], &g_ChocoboCurBuf->gaugeFrame);
        k = 208 - g_ChocoboRacers[0].stamina * 68 / g_ChocoboRacers[0].maxStamina;
        if (k > 209) {
            k = 209;
        }
        g_ChocoboCurBuf->gaugeFill.y0 = g_ChocoboCurBuf->gaugeFill.y1 = k;
        g_ChocoboCurBuf->gaugeFill.r0 = 255;
        g_ChocoboCurBuf->gaugeFill.g0 = 20;
        g_ChocoboCurBuf->gaugeFill.b0 = 20;
        addPrim(&g_ChocoboCurBuf->ot[3], &g_ChocoboCurBuf->gaugeFill);
    }
}
