//! PSYQ=3.3 CC1=2.7.2 COMM=true
// Input of the handicap reels in the Japanese releases.
#include "battle/battle_private.h"

void BattleHandicapResetInput(void) {
    g_HandicapInputFlag = 0;
    g_BattleReelInputDelay = 10;
}

// The reels to choose from are in the file loaded to the battle buffer: by seed, reel and round.
void BattleHandicapLoadReel(void) {
    s32* reels = (s32*)BATTLE_UNPACK_BUFFER;
    s32 i;

    for (i = 0; i < 3; i++) {
        g_HandicapReels[g_HandicapRound * 3 + i] = reels[g_HandicapReelSeed * 21 + i * 7 + g_HandicapRound];
    }
}

s32 BattleHandicapIsReelStopped(void) { return g_HandicapReelStopped[g_HandicapRound]; }

s32 BattleAbsS32(s32 value) { return value < 0 ? -value : value; }
