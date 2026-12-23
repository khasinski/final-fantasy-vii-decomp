//! PSYQ=3.5

#include <common.h>

typedef struct {
    /* 0x00 */ u32 flags;
    /* 0x04 */ u8 pad04[0x30];
    /* 0x34 */ s32 velX;
    /* 0x38 */ s32 velY;
    /* 0x3C */ s32 velZ;
    /* 0x40 */ u8 pad40[0x36];
    /* 0x76 */ s16 yaw;
} SnoboPlayerStop;

extern u8 g_SnoboStopTarget;
extern u8 g_SnoboStopCur;
extern u8 g_SnoboStopAlignFlag;
extern s16 g_SnoboTrackYaw;

void SnoboUpdateStopAnim(void);
s16 SnoboStepAngle(s32 target, s32 cur, s32 step);

void SnoboUpdateStopState(SnoboPlayerStop* player, s32 init) {
    if (init != 0) {
        g_SnoboStopCur = g_SnoboStopTarget;
        player->velX = 0;
        player->velZ = 0;
        player->flags |= 1;
    }

    SnoboUpdateStopAnim();

    if (g_SnoboStopAlignFlag != 0) {
        player->yaw = SnoboStepAngle(g_SnoboTrackYaw, player->yaw, 0x10);
    }
}
