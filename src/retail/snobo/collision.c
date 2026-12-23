//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x0C];
    /* 0x0C */ SnowScriptState state;
    /* 0x0E */ u8 pad0E[0x06];
    /* 0x14 */ s16 speed;
    /* 0x16 */ u8 pad16[0x1E];
    /* 0x34 */ VECTOR vel;
} SnowCollideRider;

extern u8 g_SnowCollisionTable[];
extern s16 g_SnowHeading;

void SnowPlaySfx(s32 channel, s32 sound, s32 arg2);

void SnowHandleCollision(SnowCollideRider* rider, s32 impact) {
    s32 idx;
    u16 nextState;

    idx = rider->state.bytes[0] * 9;
    if (rider->speed > 512) {
        idx++;
    }
    if (rider->speed > 1280) {
        idx++;
    }
    if (impact > 512) {
        idx += 3;
    }
    if (impact > 1024) {
        idx += 3;
    }

    nextState = g_SnowCollisionTable[idx];
    switch (nextState) {
    case 0xFF:
        break;
    case 0xFE:
        SnowPlaySfx(3, 0x135, 0);
        rider->vel.vx -= rider->vel.vx >> 2;
        rider->vel.vz -= rider->vel.vz >> 2;
        break;
    case 8:
        if ((s16)(g_SnowHeading % 12) >= 7) {
            nextState++;
        }
        /* fallthrough */
    default:
        SnowPlaySfx(3, 0xEF, 0);
        rider->state.value = nextState;
        break;
    }
}
