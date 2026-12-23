//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ u32 flags;
    /* 0x04 */ u8 pad04[0x30];
    /* 0x34 */ s32 velX;
    /* 0x38 */ s32 velY;
    /* 0x3C */ s32 velZ;
} SnowPlayer;

extern u32 g_SnowPadState;
extern u8 g_SnowBrakeFlag;

void SnowUpdateTurnState(void);

void SnowStopPlayer(SnowPlayer* player, s32 resetVel) {
    if (resetVel != 0) {
        player->velZ = 0;
        player->velX = 0;
        player->flags |= 1;
    }
    g_SnowBrakeFlag = (g_SnowPadState >> 12) & 1;
    SnowUpdateTurnState();
}
