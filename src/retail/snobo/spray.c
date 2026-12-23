//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

typedef struct {
    /* 0x00 */ s32 active;
    /* 0x04 */ s16 x;
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ s16 timer;
    /* 0x0C */ s16 vx;
    /* 0x0E */ s16 vy;
    /* 0x10 */ s16 vz;
    /* 0x12 */ s16 pad12;
    /* 0x14 */ s16 scale;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 unk1E;
} SnowSpraySlot;

extern SnowSpraySlot g_SnowSlots[8];
extern s16 g_SnowNextSlot;

typedef struct {
    /* 0x00 */ u8 pad00[0x14];
    /* 0x14 */ s16 speed;
    /* 0x16 */ u8 pad16[0x1E];
    /* 0x34 */ s32 vx;
    /* 0x38 */ s32 vy;
    /* 0x3C */ s32 vz;
    /* 0x40 */ s32 intensity;
} SnowSprayRider;

void SnowSpawnSpray(SnowSprayRider* rider) {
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

    scale = (rider->intensity >> 12) + 128;
    if (scale > 240) {
        scale = 240;
    }
    slot->scale = scale;
    slot->unk16 = 16;
    slot->unk18 = 16;
    slot->unk1A = (rider->speed >> 8) + (rider->intensity >> 16);
    slot->unk1C = 16;
    slot->unk1E = (rider->speed >> 7) + (rider->intensity >> 16);

    slot->vx = -(rider->vx >> 14);
    vy = -(rider->speed >> 7);
    slot->vy = (vy * 3) / 2;
    slot->vz = -(rider->vz >> 14);
    slot->x = 0;
    slot->y = 0;
    slot->z = 0;
    slot->timer = 8;
}
