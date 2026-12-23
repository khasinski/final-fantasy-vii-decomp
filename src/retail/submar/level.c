//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Loads the pictures of the texts and of the instruments.
void SubLoadTextures(void) {
    SysCdromStartLoadLzs(g_SubTextTim.lba, g_SubTextTim.size, (u_long*)SUB_TIM_BUFFER, NULL);
    while (SystemCdromReadChain() != 0) {
    }
    SubLoadTim((u8*)SUB_TIM_BUFFER, &g_SubTextTimInfo);

    SysCdromStartLoadLzs(g_SubGaugeTim.lba, g_SubGaugeTim.size, (u_long*)SUB_TIM_BUFFER, NULL);
    while (SystemCdromReadChain() != 0) {
    }
    SubLoadTim((u8*)SUB_TIM_BUFFER, &g_SubGaugeTimInfo);
}

// Reads the file of a mission and turns its numbers into the units of the game.
void SubLoadLevel(u8 mission) {
    u32 depth;
    u32 level;

    if (mission < 6) {
        SystemLoadFileBySector(g_SubLevelFiles[mission * 2 + SUB_FILE_LBA],
                               g_SubLevelFiles[mission * 2 + SUB_FILE_SIZE], (u_long*)g_SubFloorDepths, NULL);
        while (SystemCdromReadChain() != 0) {
        }
    }
    SubInitWaypoints(g_SubWaypoints);
    SubInitEnemies(g_SubEnemyStarts);

    depth = g_SubMinDepth;
    if (depth >= 16) {
        depth = 0;
    }
    depth = SUB_CELLS_TO_POS(depth);
    g_SubMinDepth = depth;
    level = g_SubSeaLevel;
    if (level >= 16) {
        level = 0;
    }
    g_SubSeaLevel = level;
    g_SubPlayerSpec.life = (g_SubPlayerSpec.range << 12) / g_SubPlayerSpec.speed;
    g_SubEnemySpec.life = (g_SubEnemySpec.range << 12) / g_SubEnemySpec.speed;
}
