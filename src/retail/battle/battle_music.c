//! PSYQ=3.3 CC1=2.6.3 COMM=true
// Music for the end of a battle, at its place on the retail discs.
#include "battle/battle_private.h"

extern u16 g_BattleVictoryMusicPending;
extern u16 g_BattleGameOverMusicPending;

void BattlePlayLoadedMusic(void);

#ifdef RETAIL_JP
#define LBA_GAME_OVER_MUSIC 28695
#define LBA_VICTORY_MUSIC 28696
#else
#define LBA_GAME_OVER_MUSIC 30694
#define LBA_VICTORY_MUSIC 30695
#endif

void BattleLoadVictoryMusic(void) {
    if (!(g_BattleData.flags & EVENT_BATTLE_NO_VICTORY_MUSIC)) {
        SystemLoadFileBySector(LBA_VICTORY_MUSIC, 0x1000, BATTLE_MUSIC_BUFFER, BattlePlayLoadedMusic);
        BattleCdromReadChain();
        return;
    }
    g_BattleGameOverMusicPending = 0;
    g_BattleVictoryMusicPending = 0;
}

void BattleLoadGameOverMusic(void) {
    SystemLoadFileBySector(LBA_GAME_OVER_MUSIC, 0x800, BATTLE_MUSIC_BUFFER, BattlePlayLoadedMusic);
    BattleCdromReadChain();
}
