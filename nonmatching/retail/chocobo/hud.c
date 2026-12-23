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

extern struct { s32 value; } g_yFrame, g_yFocus;
#define g_xFrame (*&g_yFrame.value)
#define g_xFocus (*&g_yFocus.value)

extern struct { s32 value; } g_yRacing;
#define g_xRacing (*&g_yRacing.value)
typedef struct { u32 addr : 24, len : 8; u32 r0 : 8, g0 : 8, b0 : 8, code : 8; } BITS;
static inline void SetHalf0(POLY_F4* p, u8 v) { p->r0 = v; }
static inline void SetHalf1(POLY_F4* p, u8 v) { p->g0 = v; }
static inline void SetHalf2(POLY_F4* p, u8 v) { p->b0 = v; }
#define PRIM g_ChocoboCurBuf->prims[g_ChocoboPrimCount]
#define ADD_PRIM(layer)                         \
    addPrim(&g_ChocoboCurBuf->ot[layer], &PRIM); \
    g_ChocoboPrimCount++

#define PLACE(i) ((SPRT*)&g_ChocoboPlaceSprites[i])
#define MOUNT(i) ((SPRT*)&g_ChocoboMountSprites[i])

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
    void* prim;

    if (!(g_xFrame & 15)) {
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

            if (g_xRacing) {
                PLACE(i)->x0 = i * 40 + 8;
                MOUNT(i)->x0 = i * 40 + 16;
                {
                    s32 top = g_ChocoboPlaceY[i];

                    MOUNT(i)->y0 = top;
                    PLACE(i)->y0 = top + 22;
                }
            } else {
                PLACE(i)->x0 = i * 50 + 16;
                MOUNT(i)->x0 = i * 50 + 24;
                {
                    s32 top = g_ChocoboPlaceY[i];

                    MOUNT(i)->y0 = top + 140;
                    PLACE(i)->y0 = top + 162;
                }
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
    if (g_xRacing) {
        if (g_ChocoboRacers[0].manualControl) {
            PRIM.ft4 = g_ChocoboManualSign;
        } else {
            PRIM.ft4 = g_ChocoboAutoSign;
        }
        ADD_PRIM(2);
    }
    for (k = 0; k < NUM_CHOCOBO; k++) {
        if (g_ChocoboCanSkip) {
            blink = g_xFrame & 8;
            PRIM.sprt = g_ChocoboSkipSprites[0];
            if (blink) {
                PRIM.sprt.clut = 0x3CE7;
            } else {
                PRIM.sprt.clut = 0x3D27;
            }
            if (!g_xRacing) {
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
            if (!g_xRacing) {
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
            if (k == g_xFocus && g_xFrame & 8) {
                {
                    CVECTOR* color = &g_ChocoboIndicatorColors[k];

                    ((P_TAG*)&g_ChocoboCurBuf->racerMarkers[k])->r0 = color->r;
                    ((P_TAG*)&g_ChocoboCurBuf->racerMarkers[k])->g0 = color->g;
                    ((P_TAG*)&g_ChocoboCurBuf->racerMarkers[k])->b0 = color->b;
                }
            } else {
                CVECTOR* color = &g_ChocoboIndicatorColors[k];

                { POLY_F4* marker = (POLY_F4*)(k * sizeof(POLY_F4) + (u32)g_ChocoboCurBuf); marker = ((ChocoboGpuBuffer*)marker)->racerMarkers; marker->r0 = color->r / 2; }
                { POLY_F4* marker = (POLY_F4*)(k * sizeof(POLY_F4) + (u32)g_ChocoboCurBuf); marker = ((ChocoboGpuBuffer*)marker)->racerMarkers; marker->g0 = color->g / 2; }
                { POLY_F4* marker = (POLY_F4*)(k * sizeof(POLY_F4) + (u32)g_ChocoboCurBuf); marker = ((ChocoboGpuBuffer*)marker)->racerMarkers; marker->b0 = color->b / 2; }
            }
            if (k == g_xFocus) {
                addPrim(&g_ChocoboCurBuf->ot[1], &g_ChocoboCurBuf->racerMarkers[k]);
            } else {
                addPrim(&g_ChocoboCurBuf->ot[2], &g_ChocoboCurBuf->racerMarkers[k]);
            }
        }
    }
    racer = g_ChocoboRacers;
    {
        void* prim = &g_ChocoboCurBuf->gauge;

        addPrim(&g_ChocoboCurBuf->ot[3], prim);
    }
    if (g_xRacing) {
        if (racer->startDelay && g_xFrame & 4) {
            g_ChocoboCurBuf->gaugeFrame.clut = 0x3CA7;
        } else {
            g_ChocoboCurBuf->gaugeFrame.clut = 0x2064;
        }
        {
            void* prim = &g_ChocoboCurBuf->gaugeFrame;

            addPrim(&g_ChocoboCurBuf->ot[2], prim);
        }
        k = 208 - racer->stamina * 68 / racer->maxStamina;
        if (k > 209) {
            k = 209;
        }
        g_ChocoboCurBuf->gaugeFill.y0 = g_ChocoboCurBuf->gaugeFill.y1 = k;
        g_ChocoboCurBuf->gaugeFill.r0 = 255;
        g_ChocoboCurBuf->gaugeFill.g0 = 20;
        g_ChocoboCurBuf->gaugeFill.b0 = 20;
        {
            void* prim = &g_ChocoboCurBuf->gaugeFill;

            addPrim(&g_ChocoboCurBuf->ot[3], prim);
        }
    }
}
