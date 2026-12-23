//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x0C];
    /* 0x0C */ SnowScriptState state;
    /* 0x0E */ s16 unk0E;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 airborneTicks;
    /* 0x14 */ s16 speed;
    /* 0x16 */ u8 pad16[0x1E];
    /* 0x34 */ VECTOR vel;
    /* 0x44 */ u8 pad44[0x22];
    /* 0x66 */ s16 unk66;
    /* 0x68 */ u8 pad68[0x0A];
    /* 0x72 */ s16 unk72;
} SnowCrashRider;

extern s16 g_SnowTurnCount;
extern u16 g_SnowFrameCounter;
extern u8 g_SnowCrashVariant;
extern u8 g_SnowCrashSlideFlag;
extern u8 g_SnowBranch;

void SnowApplyBrake(SnowCrashRider* rider);
void SnowRunScript(void);
void SnowUpdateRiderPhysics(SnowCrashRider* rider);

void SnowStateCrash(SnowCrashRider* rider, s32 init) {
    if (init) {
        if (rider->state.bytes[0] == 12) {
            rider->vel.vx = -rider->vel.vx;
            rider->vel.vz = -rider->vel.vz;
        }
        rider->vel.vx >>= 1;
        rider->vel.vz >>= 1;
        rider->unk66 = 0;
        rider->unk72 = 0;
        g_SnowTurnCount += 2;
        g_SnowCrashVariant = (rider->speed > 1280) ? (g_SnowFrameCounter % 3) + 1 : 0;
    }
    if (g_SnowCrashSlideFlag) {
        SnowApplyBrake(rider);
    }
    SnowRunScript();
    SnowUpdateRiderPhysics(rider);
}

void SnowStateSlide(SnowCrashRider* rider, s32 init) {
    if (init) {
        rider->unk66 = 0;
        g_SnowTurnCount++;
    }
    SnowApplyBrake(rider);
    SnowRunScript();
    SnowUpdateRiderPhysics(rider);
}

void SnowApplyBrake(SnowCrashRider* rider) {
    if (rider->airborneTicks < 5) {
        rider->vel.vx -= rider->vel.vx >> 5;
        rider->vel.vz -= rider->vel.vz >> 5;
        if (rider->speed < 384) {
            rider->unk72 = 3;
        }
        if ((!g_SnowBranch && rider->speed < 256) || rider->unk0E > 240) {
            rider->unk72 = 0;
            g_SnowBranch = 1;
        }
    }
}
