//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x04];
    /* 0x04 */ u8 unk04;
    /* 0x05 */ u8 unk05;
    /* 0x06 */ u16 id;
    /* 0x08 */ u8 pad08[0x1C];
    /* 0x24 */ u16 pathPos;
    /* 0x26 */ u16 targetX;
    /* 0x28 */ u16 targetY;
    /* 0x2A */ u8 pad2A[0x0A];
    /* 0x34 */ s16 dir;
    /* 0x36 */ s16 unk36;
    /* 0x38 */ s16 unk38;
    /* 0x3A */ u8 unk3A;
    /* 0x3B */ u8 unk3B;
    /* 0x3C */ u8 pad3C[0x0C];
    /* 0x48 */ s16 x;
    /* 0x4A */ s16 y;
    /* 0x4C */ u8 pad4C[0x0C];
    /* 0x58 */ s16 vel[3];
    /* 0x5E */ u8 pad5E[0x1A];
} CondorUnit;

extern s32 g_CondorLineStepX;
extern s32 g_CondorLineStepY;
extern s32 g_CondorLineDx;
extern s32 g_CondorLineDy;
extern s32 g_CondorLineErrX;
extern s32 g_CondorLineErrY;
extern s32 g_CondorLineSignX;
extern s32 g_CondorLineSignY;

s16 CondorDirToAngle(s16* vel);

static inline void CondorInitLineStepInline(s32 x0, s32 y0, s32 x1, s32 y1) {
    g_CondorLineErrY = 0;
    g_CondorLineErrX = 0;
    g_CondorLineSignY = 0;
    g_CondorLineSignX = 0;
    x1 -= x0;
    g_CondorLineDx = x1;
    if (x1 < 0) {
        g_CondorLineSignX = 1;
        g_CondorLineDx = -x1;
    }
    y0 = y1 - y0;
    g_CondorLineDy = y0;
    if (y0 < 0) {
        g_CondorLineSignY = 1;
        g_CondorLineDy = -y0;
    }
    if (g_CondorLineDx >= g_CondorLineDy) {
        g_CondorLineStepX = 0x100;
        if ((g_CondorLineDy << 8) == 0) {
            g_CondorLineStepY = 1;
        } else {
            g_CondorLineStepY = (g_CondorLineDy << 8) / g_CondorLineDx;
        }
        if (g_CondorLineStepY == 0) {
            g_CondorLineStepY = 1;
        }
    } else {
        g_CondorLineStepY = 0x100;
        if ((g_CondorLineDx << 8) == 0) {
            g_CondorLineStepX = 1;
        } else {
            g_CondorLineStepX = (g_CondorLineDx << 8) / g_CondorLineDy;
        }
        if (g_CondorLineStepX == 0) {
            g_CondorLineStepX = 1;
        }
    }
    if (g_CondorLineSignX != 0) {
        g_CondorLineStepX = -g_CondorLineStepX;
    }
    if (g_CondorLineSignY != 0) {
        g_CondorLineStepY = -g_CondorLineStepY;
    }
}

void CondorAdvanceUnitPath(CondorUnit* unit) {
    u8* base;
    u16* table;
    u16* path;
    u16 node;

    unit->unk3A = 0;
    unit->unk3B = 0;
    unit->vel[0] = 0;
    unit->vel[1] = 0;
    unit->vel[2] = 0;
    if (unit->id < 16) {
        unit->vel[1] = 0x100;
        unit->targetX = 0;
        unit->targetY = 0;
        unit->pathPos = 0;
        unit->dir = CondorDirToAngle(unit->vel);
    } else {
        base = (u8*)0x80180000;
        table = (u16*)(base + *(u16*)0x80180004);
        table += unit->pathPos >> 8;
        table = (u16*)(base + *table);
        table += unit->pathPos & 0xFF;
        node = *table;
        if ((node & 0xFF) != 0xFF) {
            unit->pathPos++;
            unit->targetX = (node & 0xFF) << 4;
            unit->targetY = 0x400 - ((node >> 8) << 4);
            CondorInitLineStepInline(unit->x, unit->y, unit->targetX, unit->targetY);
            unit->vel[0] = g_CondorLineStepX;
            unit->vel[1] = g_CondorLineStepY;
            unit->dir = CondorDirToAngle(unit->vel);
        } else {
            unit->dir = 0x800;
            unit->unk04 &= 0xFE;
        }
    }
    unit->unk38 = 0;
    unit->unk36 = 0;
}
