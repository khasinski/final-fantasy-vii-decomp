//! PSYQ=4.0 CC1=2.7.2 UNROLL=true FORCE_ADDR=true

#include <game.h>
#include <libgte.h>
#include "chocobo_retail.h"

typedef struct {
    s32 id;
    s32 place;
} ChocoboOrder;

#define PRIM g_ChocoboCurBuf->prims[g_ChocoboPrimCount]
#define ADD_PRIM(layer)                                                                                                \
    addPrim(&g_ChocoboCurBuf->ot[layer], &PRIM);                                                                       \
    g_ChocoboPrimCount++
#define ADD_BUFFER_PRIM(layer, member)                                                                                 \
    {                                                                                                                  \
        void* prim = &g_ChocoboCurBuf->member;                                                                         \
        addPrim(&g_ChocoboCurBuf->ot[layer], prim);                                                                    \
    }
#define SET_HALF_COLOR(member, value)                                                                                  \
    {                                                                                                                  \
        POLY_F4* marker = (POLY_F4*)(k * sizeof(POLY_F4) + (u32)g_ChocoboCurBuf);                                      \
        marker = ((ChocoboGpuBuffer*)marker)->racerMarkers;                                                            \
        marker->member = value / 2;                                                                                    \
    }

// Draws the order of the racers, the sign of the control mode, the map of the course and the stamina gauge.
void ChocoboDrawHud(void) {
    ChocoboOrder order[NUM_CHOCOBO];
    ChocoboOrder swap;
    Chocobo* racer;
    u32 i;
    u32 j;
    s32 k;
    s16 pos;
    s32 blink;

    if (!(g_ChocoboFrame & 15)) {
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
        for (i = 0; i < NUM_CHOCOBO; i++) {
            Chocobo* racers = g_ChocoboRacers;
            Chocobo* racer = &racers[order[i].id];

            if (g_ChocoboPlayerRacing) {
                s32 top;

                g_ChocoboPlaceSprites[i].x0 = i * 40 + 8;
                g_ChocoboMountSprites[i].x0 = i * 40 + 16;
                top = g_ChocoboPlaceY[i];
                g_ChocoboMountSprites[i].y0 = top;
                g_ChocoboPlaceSprites[i].y0 = top + 22;
            } else {
                s32 top;

                g_ChocoboPlaceSprites[i].x0 = i * 50 + 16;
                g_ChocoboMountSprites[i].x0 = i * 50 + 24;
                top = g_ChocoboPlaceY[i];
                g_ChocoboMountSprites[i].y0 = top + 140;
                g_ChocoboPlaceSprites[i].y0 = top + 162;
            }
            g_ChocoboMountSprites[i].u0 = racer->mountModel * 24 + 48;
            g_ChocoboMountSprites[i].v0 = 199;
            if (racer->finished) {
                g_ChocoboPlaceSprites[i].u0 = g_ChocoboFinishFrames[racer->finishPlace] * 32;
            } else {
                g_ChocoboPlaceSprites[i].u0 = g_ChocoboMoodFrames[racer->animation] * 32;
            }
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
    if (g_ChocoboPlayerRacing) {
        if (g_ChocoboRacers[0].manualControl) {
            PRIM.ft4 = g_ChocoboManualSign;
        } else {
            PRIM.ft4 = g_ChocoboAutoSign;
        }
        ADD_PRIM(2);
    }
    for (k = 0; k < NUM_CHOCOBO; k++) {
        if (g_ChocoboCanSkip) {
            blink = g_ChocoboFrame & 8;
            PRIM.sprt = g_ChocoboSkipSprites[0];
            if (blink) {
                PRIM.sprt.clut = 0x3CE7;
            } else {
                PRIM.sprt.clut = 0x3D27;
            }
            if (!g_ChocoboPlayerRacing) {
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
            if (!g_ChocoboPlayerRacing) {
                PRIM.sprt.y0 += 140;
                PRIM.sprt.x0 += 18;
            }
            ADD_PRIM(3);
        }
        if (g_ChocoboRaceStarted) {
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
            if (k == g_ChocoboFocusRacer && g_ChocoboFrame & 8) {
                CVECTOR* color = &g_ChocoboIndicatorColors[k];

                ((P_TAG*)&g_ChocoboCurBuf->racerMarkers[k])->r0 = color->r;
                ((P_TAG*)&g_ChocoboCurBuf->racerMarkers[k])->g0 = color->g;
                ((P_TAG*)&g_ChocoboCurBuf->racerMarkers[k])->b0 = color->b;
            } else {
                CVECTOR* color = &g_ChocoboIndicatorColors[k];

                SET_HALF_COLOR(r0, color->r);
                SET_HALF_COLOR(g0, color->g);
                SET_HALF_COLOR(b0, color->b);
            }
            if (k == g_ChocoboFocusRacer) {
                addPrim(&g_ChocoboCurBuf->ot[1], &g_ChocoboCurBuf->racerMarkers[k]);
            } else {
                addPrim(&g_ChocoboCurBuf->ot[2], &g_ChocoboCurBuf->racerMarkers[k]);
            }
        }
    }
    racer = g_ChocoboRacers;
    ADD_BUFFER_PRIM(3, courseMap);
    if (g_ChocoboPlayerRacing) {
        if (racer->dashTime && g_ChocoboFrame & 4) {
            g_ChocoboCurBuf->gaugeFrame.clut = 0x3CA7;
        } else {
            g_ChocoboCurBuf->gaugeFrame.clut = 0x2064;
        }
        ADD_BUFFER_PRIM(2, gaugeFrame);
        k = 208 - racer->stamina * 68 / racer->maxStamina;
        if (k > 209) {
            k = 209;
        }
        g_ChocoboCurBuf->gaugeFill.y0 = g_ChocoboCurBuf->gaugeFill.y1 = k;
        g_ChocoboCurBuf->gaugeFill.r0 = 255;
        g_ChocoboCurBuf->gaugeFill.g0 = 20;
        g_ChocoboCurBuf->gaugeFill.b0 = 20;
        ADD_BUFFER_PRIM(3, gaugeFill);
    }
}
