//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x14];
    /* 0x14 */ s16 speed;
    /* 0x16 */ u8 pad16[0x1E];
    /* 0x34 */ s32 velX;
    /* 0x38 */ s32 velY;
    /* 0x3C */ s32 velZ;
    /* 0x40 */ u8 pad40[0x36];
    /* 0x76 */ s16 yaw;
} SnowPlayer;

s16 SnowStepAngle(s32 target, s32 cur, s32 step);

void SnowAlignYawToVel(SnowPlayer* player) {
    if (player->speed >= 0x80) {
        player->yaw = SnowStepAngle(ratan2(player->velX, player->velZ) + 0x800, player->yaw, 0x10);
    }
}
