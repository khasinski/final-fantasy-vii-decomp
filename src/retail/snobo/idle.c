//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x0C];
    /* 0x0C */ SnowScriptState state;
    /* 0x0E */ u8 pad0E[0x04];
    /* 0x12 */ s16 airborneTicks;
    /* 0x14 */ s16 speed;
    /* 0x16 */ u8 pad16[0x50];
    /* 0x66 */ s16 unk66;
    /* 0x68 */ u8 pad68[0x0A];
    /* 0x72 */ s16 unk72;
    /* 0x74 */ s16 pad74;
    /* 0x76 */ s16 spinAngle;
} SnowIdleRider;

extern u8 g_SnowBranch;
extern u32 g_SnowButtons;
extern u32 g_SnowPressedButtons;

void SnowRunScript(void);
s32 SnowGetSteerMode(SnowIdleRider* rider);
void SnowUpdateRiderPhysics(SnowIdleRider* rider);

void SnowStateIdle(SnowIdleRider* rider) {
#ifdef SNOW_SECOND_COURSE
    rider->unk66 = 0;
    rider->unk72 = 0;
#else
    rider->unk72 = 0;
    rider->unk66 = 0;
#endif
    g_SnowBranch = rider->speed < 256;
    SnowRunScript();

    if ((g_SnowPressedButtons & 0x40) && rider->airborneTicks < 8) {
        rider->state.value = SnowGetSteerMode(rider);
    } else if (g_SnowButtons & 0x8000) {
        if (rider->speed > 32) {
            rider->state.value = 0x11;
        } else {
            rider->spinAngle -= 32;
        }
    } else if (g_SnowButtons & 0x2000) {
        if (rider->speed > 32) {
            rider->state.value = 0x12;
        } else {
            rider->spinAngle += 32;
        }
    } else if ((g_SnowButtons & 0x4080) && rider->speed > 256) {
        rider->state.value = 0x16;
    } else if (rider->speed < 256 && (g_SnowButtons & 0x1000)) {
        rider->state.value = 2;
    }

    SnowUpdateRiderPhysics(rider);
}
