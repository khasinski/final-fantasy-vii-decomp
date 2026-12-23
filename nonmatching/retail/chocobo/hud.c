//! PSYQ=4.0 CC1=2.7.2 UNROLL=true
#include <game.h>
#include <libgte.h>
#include "../../../src/retail/chocobo/chocobo_retail.h"

extern struct { s32 value; } g_xCount2;
extern struct { ChocoboGpuBuffer* value; } g_xCurBuf;
#define g_ChocoboPrimCount (*&g_xCount2.value)
#define g_ChocoboCurBuf (*&g_xCurBuf.value)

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
    SPRT* place;
    SPRT* mount;
    u32 i;
    u32 j;
    s32 k;
    s16 pos;
    s32 blink;
    s32 y;
    CVECTOR* color;
    POLY_F4* marker;

    if (!(g_ChocoboPadState.frame & 15)) {
        for (i = 0; i < NUM_CHOCOBO; i++) {
            racer = &g_ChocoboRacers[i];
            if (racer->finished) {
                order[i].place = racer->finishPlace;
            } else {
                order[i].place = racer->rank + 10;
            }
            order[i].id = i;
        }
        for (i = 0; i < NUM_CHOCOBO; i++) {
            for (j = 0; j < NUM_CHOCOBO - 1; j++) {
                if (order[j].place > order[j + 1].place) {
                    swap = order[j];
                    order[j] = order[j + 1];
                    order[j + 1] = swap;
                }
            }
        }
        place = g_ChocoboPlaceSprites;
        mount = g_ChocoboMountSprites;
        for (i = 0; i < NUM_CHOCOBO; i++) {
            racer = &g_ChocoboRacers[order[i].id];
            if (g_ChocoboModeFlags.playerRacing) {
                y = g_ChocoboPlaceY[i];
                place[i].x0 = i * 40 + 8;
                mount[i].x0 = i * 40 + 16;
                mount[i].y0 = y;
                place[i].y0 = y + 22;
            } else {
                y = g_ChocoboPlaceY[i];
                place[i].x0 = i * 50 + 16;
                mount[i].x0 = i * 50 + 24;
                mount[i].y0 = y + 140;
                place[i].y0 = y + 162;
            }
            mount[i].u0 = racer->mountModel * 24 + 48;
            mount[i].v0 = 199;
            place[i].u0 =
                (racer->finished ? g_ChocoboFinishFrames[racer->finishPlace] : g_ChocoboMoodFrames[racer->animation]) * 32;
            place[i].v0 = 223;
            mount[i].clut = getClut(624, 245);
            place[i].clut = getClut(624, racer->mountModel + 250);
            mount[i].w = mount[i].h = 24;
            place[i].w = place[i].h = 32;
            *(u32*)&mount[i].r0 = 0x64808080;
            *(u32*)&place[i].r0 = 0x64808080;
            setlen(&mount[i], 4);
            setlen(&place[i], 4);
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
            blink = g_ChocoboPadState.frame & 8;
            PRIM.sprt = g_ChocoboSkipSprites[0];
            if (blink) {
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
            if (blink) {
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
        racer = &g_ChocoboRacers[k];
        if (!racer->finished) {
            ChocoboGpuBuffer* buffer = g_ChocoboCurBuf;

            pos = racer->pos.vx / 650;
            buffer->racerMarkers[k].x0 = buffer->racerMarkers[k].x2 = pos + 282;
            buffer->racerMarkers[k].x1 = buffer->racerMarkers[k].x3 = pos + 285;
            pos = racer->pos.vz / 610;
            buffer->racerMarkers[k].y0 = buffer->racerMarkers[k].y1 = pos + 40;
            buffer->racerMarkers[k].y2 = buffer->racerMarkers[k].y3 = pos + 43;
            if (k == g_ChocoboPadState.focusRacer && g_ChocoboPadState.frame & 8) {
                color = &g_ChocoboIndicatorColors[k];
                g_ChocoboCurBuf->racerMarkers[k].r0 = color->r;
                g_ChocoboCurBuf->racerMarkers[k].g0 = color->g;
                g_ChocoboCurBuf->racerMarkers[k].b0 = color->b;
            } else {
                color = &g_ChocoboIndicatorColors[k];
                marker = &g_ChocoboCurBuf->racerMarkers[k];
                marker->r0 = color->r / 2;
                marker = &g_ChocoboCurBuf->racerMarkers[k];
                marker->g0 = color->g / 2;
                marker = &g_ChocoboCurBuf->racerMarkers[k];
                marker->b0 = color->b / 2;
            }
            if (k == g_ChocoboPadState.focusRacer) {
                addPrim(&g_ChocoboCurBuf->ot[1], &g_ChocoboCurBuf->racerMarkers[k]);
            } else {
                addPrim(&g_ChocoboCurBuf->ot[2], &g_ChocoboCurBuf->racerMarkers[k]);
            }
        }
    }
    racer = g_ChocoboRacers;
    addPrim(&g_ChocoboCurBuf->ot[3], &g_ChocoboCurBuf->gauge);
    if (g_ChocoboModeFlags.playerRacing) {
        if (racer->startDelay && g_ChocoboPadState.frame & 4) {
            g_ChocoboCurBuf->gaugeFrame.clut = 0x3CA7;
        } else {
            g_ChocoboCurBuf->gaugeFrame.clut = 0x2064;
        }
        addPrim(&g_ChocoboCurBuf->ot[2], &g_ChocoboCurBuf->gaugeFrame);
        k = 208 - racer->stamina * 68 / racer->maxStamina;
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
