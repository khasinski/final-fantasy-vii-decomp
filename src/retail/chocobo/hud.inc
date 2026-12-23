#include <game.h>
#include <libgte.h>
#include "chocobo_retail.h"

typedef struct {
    s32 id;
    s32 place;
} ChocoboOrder;

typedef struct {
    s32 count;
} ChocoboPrimCounter;

typedef struct {
    ChocoboGpuBuffer* current;
} ChocoboBufferRef;

extern SPRT g_ChocoboPlaceSprites[NUM_CHOCOBO];
extern SPRT g_ChocoboMountSprites[NUM_CHOCOBO];
extern s32 g_ChocoboMoodFrames[5];
extern s32 g_ChocoboFinishFrames[7];
extern SPRT g_ChocoboSkipSprites[2];
extern POLY_FT4 g_ChocoboManualSign;
extern POLY_FT4 g_ChocoboAutoSign;
extern s32 g_ChocoboPlaceY[NUM_CHOCOBO];

// The compiler keeps the addresses of these variables in registers.
#define BUFFER (*&((ChocoboBufferRef*)&g_ChocoboCurBuf)->current)
#define PRIM_COUNT (*&((ChocoboPrimCounter*)&g_ChocoboPrimCount)->count)
#define FRAME (*&g_ChocoboPadState.frame)
#define FOCUS_RACER (*&g_ChocoboFocus.racer)
#define PLAYER_RACING (*&g_ChocoboModeFlags.playerRacing)

#define PLACE(i) ((SPRT*)&g_ChocoboPlaceSprites[i])
#define MOUNT(i) ((SPRT*)&g_ChocoboMountSprites[i])
#define PRIM BUFFER->prims[PRIM_COUNT]
#define ADD_PRIM(layer)                                                                                                \
    addPrim(&BUFFER->ot[layer], &PRIM);                                                                                \
    PRIM_COUNT++
#define ADD_BUFFER_PRIM(layer, member)                                                                                 \
    {                                                                                                                  \
        void* prim = &BUFFER->member;                                                                                  \
        addPrim(&BUFFER->ot[layer], prim);                                                                             \
    }
#define SET_HALF_COLOR(member, value)                                                                                  \
    {                                                                                                                  \
        POLY_F4* marker = (POLY_F4*)(k * sizeof(POLY_F4) + (u32)BUFFER);                                               \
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

    if (!(FRAME & 15)) {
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

            if (PLAYER_RACING) {
                s32 top;

                PLACE(i)->x0 = i * 40 + 8;
                MOUNT(i)->x0 = i * 40 + 16;
                top = g_ChocoboPlaceY[i];
                MOUNT(i)->y0 = top;
                PLACE(i)->y0 = top + 22;
            } else {
                s32 top;

                PLACE(i)->x0 = i * 50 + 16;
                MOUNT(i)->x0 = i * 50 + 24;
                top = g_ChocoboPlaceY[i];
                MOUNT(i)->y0 = top + 140;
                PLACE(i)->y0 = top + 162;
            }
            MOUNT(i)->u0 = racer->mountModel * 24 + 48;
            MOUNT(i)->v0 = 199;
            if (racer->finished) {
                PLACE(i)->u0 = g_ChocoboFinishFrames[racer->finishPlace] * 32;
            } else {
                PLACE(i)->u0 = g_ChocoboMoodFrames[racer->animation] * 32;
            }
            PLACE(i)->v0 = 223;
            MOUNT(i)->clut = getClut(624, 245);
            PLACE(i)->clut = getClut(624, racer->mountModel + 250);
            MOUNT(i)->w = MOUNT(i)->h = 24;
            PLACE(i)->w = PLACE(i)->h = 32;
            *(u32*)&MOUNT(i)->r0 = 0x64808080;
            *(u32*)&PLACE(i)->r0 = 0x64808080;
            setlen(MOUNT(i), 4);
            setlen(PLACE(i), 4);
        }
    }
    if (PLAYER_RACING) {
        if (g_ChocoboRacers[0].manualControl) {
            PRIM.ft4 = g_ChocoboManualSign;
        } else {
            PRIM.ft4 = g_ChocoboAutoSign;
        }
        ADD_PRIM(2);
    }
    for (k = 0; k < NUM_CHOCOBO; k++) {
        if (g_ChocoboCanSkip) {
            blink = FRAME & 8;
            PRIM.sprt = g_ChocoboSkipSprites[0];
            if (blink) {
                PRIM.sprt.clut = 0x3CE7;
            } else {
                PRIM.sprt.clut = 0x3D27;
            }
            if (!PLAYER_RACING) {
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
            if (!PLAYER_RACING) {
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
            ChocoboGpuBuffer* buffer = BUFFER;

            pos = racer->pos.vx / 650;
            buffer->racerMarkers[k].x0 = buffer->racerMarkers[k].x2 = pos + 282;
            buffer->racerMarkers[k].x1 = buffer->racerMarkers[k].x3 = pos + 285;
            pos = racer->pos.vz / 610;
            buffer->racerMarkers[k].y0 = buffer->racerMarkers[k].y1 = pos + 40;
            buffer->racerMarkers[k].y2 = buffer->racerMarkers[k].y3 = pos + 43;
            if (k == FOCUS_RACER && FRAME & 8) {
                CVECTOR* color = &g_ChocoboIndicatorColors[k];

                ((P_TAG*)&BUFFER->racerMarkers[k])->r0 = color->r;
                ((P_TAG*)&BUFFER->racerMarkers[k])->g0 = color->g;
                ((P_TAG*)&BUFFER->racerMarkers[k])->b0 = color->b;
            } else {
                CVECTOR* color = &g_ChocoboIndicatorColors[k];

                SET_HALF_COLOR(r0, color->r);
                SET_HALF_COLOR(g0, color->g);
                SET_HALF_COLOR(b0, color->b);
            }
            if (k == FOCUS_RACER) {
                addPrim(&BUFFER->ot[1], &BUFFER->racerMarkers[k]);
            } else {
                addPrim(&BUFFER->ot[2], &BUFFER->racerMarkers[k]);
            }
        }
    }
    racer = g_ChocoboRacers;
    ADD_BUFFER_PRIM(3, gauge);
    if (PLAYER_RACING) {
        if (racer->startDelay && FRAME & 4) {
            BUFFER->gaugeFrame.clut = 0x3CA7;
        } else {
            BUFFER->gaugeFrame.clut = 0x2064;
        }
        ADD_BUFFER_PRIM(2, gaugeFrame);
        k = 208 - racer->stamina * 68 / racer->maxStamina;
        if (k > 209) {
            k = 209;
        }
        BUFFER->gaugeFill.y0 = BUFFER->gaugeFill.y1 = k;
        BUFFER->gaugeFill.r0 = 255;
        BUFFER->gaugeFill.g0 = 20;
        BUFFER->gaugeFill.b0 = 20;
        ADD_BUFFER_PRIM(3, gaugeFill);
    }
}
