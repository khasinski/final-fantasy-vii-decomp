//! PSYQ=3.5 CC1=2.6.3 COMM=true
#include "props.h"
#include "snow.h"
#include <libgpu.h>
#include <inline_o.h>
#include <gtemac.h>

typedef struct {
    /* 0x00 */ MATRIX mat;
    /* 0x20 */ s16 xformMode;
    /* 0x22 */ s16 objIdx;
    /* 0x24 */ u32 drawMode;
    /* 0x28 */ u32 flags;
} SnoboTmdQueueItem;

extern SnoboTmdQueueItem g_SnoboTmdQueue[];
extern s16 g_SnoboTmdQueueCount;
extern s16 g_SnowCurSec;
extern u8 g_SnowHudActive;
extern s16 g_SnowGoalTimer;

void SnowRestorePosition(void);

// The second course rotates its props in the X, Y, Z order, and lets some of them
// stay after their section is passed.
#ifdef SNOW_SECOND_COURSE
#define SnowRotateProp RotMatrix
#define SNOW_KEEPS(prop) ((prop)->active & SNOW_PROP_KEPT)
#define SNOW_UPDATE(prop, work) (prop)->init.update(prop, work)
#else
#define SnowRotateProp RotMatrixYXZ
#define SNOW_KEEPS(prop) 0
#define SNOW_UPDATE(prop, work) (prop)->init.update(prop)
#endif

void SnowUpdateProps(SnowPropWork* work) {
    SnowProp* prop;
    SnoboTmdQueueItem* item;
    SnoboTmdQueueItem* sub;
    SnowPos* rider;
    s16* cell;
    s32 radius;
    s32 slot;
    s32 value;
    s32 delta;
    s32 i;

    work->section = g_SnowCurSec;
    work->running = g_SnowHudActive;
    rider = &work->rider;
    rider->x = g_SnowRider.position.vx >> 12;
    rider->y = g_SnowRider.position.vy >> 12;
    rider->z = g_SnowRider.position.vz >> 12;
    for (i = 0, prop = g_SnowEffects; i < SNOW_MAX_PROPS; i++, prop++) {
        if (!prop->active) {
            continue;
        }
        if (!SNOW_KEEPS(prop) && prop->section < work->section) {
            prop->active = 0;
            g_SnowEffectCount = i;
            continue;
        }
        if (work->running && prop->init.update) {
            SNOW_UPDATE(prop, work);
            if (!prop->active) {
                continue;
            }
        }
        if (prop->fade & 1) {
            continue;
        }

        if (!prop->init.rot.pad) {
            SnowRotateProp(&prop->init.rot, &work->mat);
            delta = prop->init.scaleShift;
            if (delta) {
                cell = work->mat.m[0];
                for (value = 8; value != -1; value--) {
                    *cell++ <<= delta;
                }
            }
            prop->matrix = work->mat;
            prop->init.rot.pad = 1;
        } else {
            work->mat = prop->matrix;
        }
        work->mat.t[0] = (prop->init.pos.x >> 12) - work->origin.x;
        work->mat.t[1] = (prop->init.pos.y >> 12) - work->origin.y;
        work->mat.t[2] = (prop->init.pos.z >> 12) - work->origin.z;
        gte_CompMatrix(&work->camera, &work->mat, &work->mat);

#ifdef SNOW_SECOND_COURSE
        if (prop->init.model)
#endif
        {
            item = &g_SnoboTmdQueue[g_SnoboTmdQueueCount++];
            item->mat = work->mat;
            item->xformMode = 0;
            item->objIdx = prop->init.model;
            item->drawMode = prop->init.drawMode;
            item->flags = prop->init.drawFlags;
            if (prop->init.subModel) {
                sub = &g_SnoboTmdQueue[g_SnoboTmdQueueCount++];
                sub->xformMode = 2;
                sub->objIdx = prop->init.subModel;
                sub->drawMode = prop->init.drawMode;
                sub->flags = prop->init.drawFlags;
            }
        }

        if (!prop->init.hitRadius || (!SNOW_KEEPS(prop) && prop->section != work->section)) {
            continue;
        }
        // A rider who is already falling is spared for the first frames.
        switch (g_SnowRider.state.bytes[0]) {
        case 10:
        case 12:
        case 14:
            if (g_SnowRider.stateTicks < 8) {
                continue;
            }
        }
        delta = prop->init.pos.y >> 12;
        value = delta - prop->init.hitAbove;
        if (rider->y < value) {
            continue;
        }
        value = delta + 0x100;
        if (rider->y > value) {
            continue;
        }
        value = delta - prop->init.hitBelow;
        slot = rider->y < value;
        radius = prop->init.hitRadius;
        delta = rider->x - (prop->init.pos.x >> 12);
        value = abs(delta);
        if (value > radius) {
            continue;
        }
        delta = rider->z - (prop->init.pos.z >> 12);
        delta = abs(delta);
        if (delta > radius || SquareRoot0(value * value + delta * delta) > radius) {
            continue;
        }

        prop->hitFlags |= 1;
        if (prop->init.hitState[0] == 0xFF) {
            continue;
        }
        SnowRestorePosition();
        if (g_SnowRider.speed > 0x100) {
            prop->hitFlags |= 2;
            prop->hitVx = g_SnowRider.velocityX;
            prop->hitVz = g_SnowRider.velocityZ;
            slot += 2;
        }
        if (prop->init.hitState[slot]) {
            value = prop->init.hitState[slot];
            if (value == 0x80) {
#if defined(SNOW_SECOND_COURSE) && !defined(RETAIL_JP)
                if (g_SnowRider.state.bytes[0] >= 11 && g_SnowRider.state.bytes[0] <= 15) {
#else
                if (g_SnowRider.state.bytes[0] == 11) {
#endif
                    value = 12;
                } else {
                    value = g_SnowRider.speed > 0x280 ? 8 : 12;
                }
            }
#ifdef SNOW_SECOND_COURSE
            else if (value == 0x81) {
                value = 12;
                g_SnowRider.velocityX >>= 2;
                g_SnowRider.velocityZ >>= 2;
            }
#endif
            if (value == 8) {
                if ((s16)(g_SnowGoalTimer % 12) >= 6) {
                    value = 9;
                }
                g_SnowRider.velocityX -= g_SnowRider.velocityX >> 1;
                g_SnowRider.velocityZ -= g_SnowRider.velocityZ >> 1;
            }
            g_SnowRider.state.value = value;
        } else {
            g_SnowRider.velocityX = g_SnowRider.velocityZ = 0;
        }
    }
}
