//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x0C];
    /* 0x0C */ s16 state;
} SnowPlayer;

extern u8 g_SnowBoostTimer;
extern u32 g_SnowPadState;

void SnowUpdateTurnState(void);

void SnowCheckBoostState(SnowPlayer* player) {
    SnowUpdateTurnState();
    if (g_SnowBoostTimer != 0 && (g_SnowPadState & 0x1000)) {
        player->state = 2;
    }
}
