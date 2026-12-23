//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "snow.h"
#include <libgpu.h>
#include <psxsdk/inline_o.h>

#define SNOW_SPRAY_COUNT 8

// Snow thrown up by the board. It drifts away from the rider while it grows and fades.
typedef struct {
    /* 0x00 */ s32 active;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 bottom; // the lower edge on the screen, below the projected point
    /* 0x0C */ s16 vx;
    /* 0x0E */ s16 vy;
    /* 0x10 */ s16 vz;
    /* 0x12 */ s16 pad12;
    /* 0x14 */ s16 level;
    /* 0x16 */ s16 fade;
    /* 0x18 */ s16 width;
    /* 0x1A */ s16 widthStep;
    /* 0x1C */ s16 height;
    /* 0x1E */ s16 heightStep;
} SnowSpraySlot;

// POLY_FT4 with its fields joined into words.
typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 colorCode;
    /* 0x08 */ u32 xy0;
    /* 0x0C */ u32 uvClut;
    /* 0x10 */ u32 xy1;
    /* 0x14 */ u32 uvPage;
    /* 0x18 */ u32 xy2;
    /* 0x1C */ u32 uv2;
    /* 0x20 */ u32 xy3;
    /* 0x24 */ u32 uv3;
} SnowSprayQuad;

// Work areas in the scratchpad.
typedef struct {
    /* 0x00 */ s32 depth;
    /* 0x04 */ DVECTOR screen;
    /* 0x08 */ u8 pad08[0x38];
    /* 0x40 */ MATRIX camera;
    /* 0x60 */ MATRIX mat;
} SnowSprayWork;

typedef struct {
    /* 0x00 */ DVECTOR screen;
    /* 0x04 */ s32 depth;
    /* 0x08 */ u8 pad08[8];
    /* 0x10 */ SVECTOR local;
    /* 0x18 */ u8 pad18[0x28];
    /* 0x40 */ MATRIX mat;
} SnowWakeWork;

#define SNOW_SET_TAG(prim, words) (*(u32*)(prim) = (words) << 24)
#define SNOW_PAIR(x, y) (((y) << 16) | (u16)(x))
#define SNOW_UV(u, v) ((u16)(((v) << 8) | (u)))
#define SNOW_SEGMENT_NO_SPRAY 0x10
#define SNOW_SURFACE_NO_SPRAY 4

extern SnowSpraySlot g_SnowSlots[SNOW_SPRAY_COUNT];
extern s16 g_SnowNextSlot;
extern SnowPoint g_SnowCamPos;
#ifdef SNOW_SECOND_COURSE
extern SnowCourse* g_SnowCourse;
extern s16 g_SnowSegment;
extern s16 g_Snow2FinishFlag; // a trial against the time
#else
extern u8 g_SnoboSurfaceType;
#endif
extern u16 g_SnowWakeFrame;
extern u8* g_SnoboPrimPtr;
extern u_long* g_SnoboOt;

void SnowClearSlots(void) {
    SnowSpraySlot* slot;
    s32 i;

    g_SnowNextSlot = 0;
    slot = g_SnowSlots;
    for (i = LEN(g_SnowSlots) - 1; i != -1; --i) {
        slot->active = 0;
        slot++;
    }
}

void SnowSpawnSpray(SnowRider* rider) {
    s32 idx;
    s32 attempts;
    SnowSpraySlot* slot;
    s32 scale;
    s32 vy;

    if (rider->speed < 128) {
        return;
    }

    idx = g_SnowNextSlot;
    attempts = 8;
    while (g_SnowSlots[idx].active && --attempts) {
        idx = (idx + 1) & 7;
    }

    slot = &g_SnowSlots[idx];
    slot->active = 1;
    g_SnowNextSlot = (idx + 1) & 7;

    scale = (rider->gravity >> 12) + 128;
    if (scale > 240) {
        scale = 240;
    }
    slot->level = scale;
    slot->fade = 16;
    slot->width = 16;
    slot->widthStep = (rider->speed >> 8) + (rider->gravity >> 16);
    slot->height = 16;
    slot->heightStep = (rider->speed >> 7) + (rider->gravity >> 16);

    slot->vx = -(rider->velocityX >> 14);
    vy = -(rider->speed >> 7);
    slot->vy = (vy * 3) / 2;
    slot->vz = -(rider->velocityZ >> 14);
    slot->x = 0;
    slot->y = 0;
    slot->z = 0;
    slot->bottom = 8;
}

#if !defined(SNOW_SECOND_COURSE) || defined(RETAIL_JP)
// Draws the clouds of snow around the rider and moves them on, unless the game is paused.
void SnowDrawSpray(SnowRider* rider, MATRIX* camera, SnowSprayWork* work, s32 moving) {
    SnowSpraySlot* slot;
    SnowSprayQuad* quad;
    s32 i;

    work->camera = *camera;
    work->mat.m[0][0] = 0x1000;
    work->mat.m[0][1] = 0;
    work->mat.m[0][2] = 0;
    work->mat.m[1][0] = 0;
    work->mat.m[1][1] = 0x1000;
    work->mat.m[1][2] = 0;
    work->mat.m[2][0] = 0;
    work->mat.m[2][1] = 0;
    work->mat.m[2][2] = 0x1000;
    work->mat.t[0] = (rider->position.vx >> 12) - g_SnowCamPos.x;
    work->mat.t[1] = (rider->position.vy >> 12) - g_SnowCamPos.y;
    work->mat.t[2] = (rider->position.vz >> 12) - g_SnowCamPos.z;
    CompMatrix(&work->camera, &work->mat, &work->mat);
    SetRotMatrix(&work->mat);
    SetTransMatrix(&work->mat);
    slot = g_SnowSlots;
    quad = (SnowSprayQuad*)g_SnoboPrimPtr;
    for (i = LEN(g_SnowSlots) - 1; i != -1; slot++, --i) {
        s16 left;
        s16 right;
        s16 top;
        s16 bottom;
        s32 y;

        if (!slot->active) {
            continue;
        }
        gte_ldv0(&slot->x);
        gte_rtps();
        gte_stsxy(&work->screen);
        gte_stszotz(&work->depth);
        left = work->screen.vx - slot->width;
        right = work->screen.vx + slot->width;
        y = work->screen.vy;
        bottom = y + slot->bottom;
        top = bottom - slot->height;
        if (top < -120 || bottom > 120) {
            slot->active = 0;
            continue;
        }
        quad->xy0 = SNOW_PAIR(left, top);
        quad->xy1 = SNOW_PAIR(right, top);
        quad->xy2 = SNOW_PAIR(left, bottom);
        quad->xy3 = SNOW_PAIR(right, bottom);
        SNOW_SET_TAG(quad, 9);
        quad->colorCode = 0x2E000000 | (slot->level << 16) | (slot->level << 8) | slot->level;
        quad->uvClut = 0x78C08000;
        quad->uvPage = (getTPage(0, 1, 0x140, 0x100) << 16) | 0x801F;
        quad->uv2 = 0x8F00;
        quad->uv3 = 0x8F1F;
        addPrim(&g_SnoboOt[1], quad);
        quad++;
        if (moving) {
            slot->level -= slot->fade;
            if (slot->level < 8) {
                slot->active = 0;
                continue;
            }
            slot->x += slot->vx;
            slot->y += slot->vy;
            slot->z += slot->vz;
            slot->width += slot->widthStep;
            slot->height += slot->heightStep;
            slot->bottom += 4;
        }
    }
    g_SnoboPrimPtr = (u8*)quad;
}
#endif

// Draws the cloud of snow behind the board. It gets lighter with the speed and is gone once the rider is in the air.
void SnowDrawWake(SnowRider* rider, MATRIX* camera, SnowWakeWork* work, s32 moving) {
    SnowSprayQuad* quad;
    s32 level;
    s32 x;
    s32 y; // on the screen, then in the texture page
    s32 row;
    s16 left;
    s16 right;
    s16 top;
    s16 bottom;

#ifdef SNOW_SECOND_COURSE
#ifdef RETAIL_JP
    if (g_Snow2FinishFlag) {
        return;
    }
#endif
    if (g_SnowCourse->flags[g_SnowSegment] & SNOW_SEGMENT_NO_SPRAY) {
        return;
    }
#endif
    if (moving) {
        g_SnowWakeFrame++;
    }
    if (rider->airborneTicks >= 3) {
        return;
    }
#ifndef SNOW_SECOND_COURSE
    if (g_SnoboSurfaceType & SNOW_SURFACE_NO_SPRAY) {
        return;
    }
#endif
    quad = (SnowSprayQuad*)g_SnoboPrimPtr;
    SNOW_SET_TAG(quad, 9);
    level = rider->speed >> 3;
    if ((u32)level > 240) {
        level = 240;
    }
    quad->colorCode = 0x2E000000 | (level << 16) | (level << 8) | level;
    work->local.vx = (rider->position.vx >> 12) - g_SnowCamPos.x;
    work->local.vy = (rider->position.vy >> 12) - g_SnowCamPos.y;
    work->local.vz = (rider->position.vz >> 12) - g_SnowCamPos.z;
    ApplyMatrix(camera, &work->local, (VECTOR*)work->mat.t);
    work->mat.t[0] += camera->t[0];
    work->mat.t[1] += camera->t[1];
    work->mat.t[2] += camera->t[2];
    SetTransMatrix(&work->mat);
    work->local.vx = work->local.vy = work->local.vz = 0;
    gte_ldv0(&work->local);
    gte_rtps();
    gte_stsxy(&work->screen);
    gte_stszotz(&work->depth);
    x = work->screen.vx;
    y = work->screen.vy;
    left = x - 32;
    right = x + 32;
    top = y - 40;
    bottom = y + 24;
    y = ((g_SnowWakeFrame << 4) & 0x60) + 0x80; // four pictures, one above the other
    quad->xy0 = SNOW_PAIR(left, top);
    quad->xy1 = SNOW_PAIR(right, top);
    quad->xy2 = SNOW_PAIR(left, bottom);
    quad->xy3 = SNOW_PAIR(right, bottom);
    row = SNOW_UV(0, y);
    quad->uvClut = row | 0x78C00000;
    quad->uvPage = row | ((getTPage(0, 1, 0x140, 0x100) << 16) | 31);
    quad->uv2 = SNOW_UV(0, y + 31);
    quad->uv3 = SNOW_UV(31, y + 31);
#ifdef SNOW_SECOND_COURSE
    addPrim(&g_SnoboOt[1], quad);
#else
    AddPrim(&g_SnoboOt[1], quad);
#endif
    g_SnoboPrimPtr = (u8*)(quad + 1);
}
