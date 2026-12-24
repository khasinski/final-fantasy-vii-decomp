//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "main/main_private.h"
#include <libcd.h>
#include "main/cd.h"
#include "disc_files.h"

// Files of the BATTLE directory, by YamadaFile. The sizes of KERNEL.BIN and BROM.BIN are not those of this disc
// (4065 and 901)
Yamada g_YamadaTable[YAMADA_FILE_NUM + 1] = {
    {DISC_FILE(BATTLE_BATTLE_BIN)},
    {LBA_BATTLE_KERNEL_BIN, 4060},
    {DISC_FILE(BATTLE_WINDOW_BIN)},
    {DISC_FILE(BATTLE_SAVEDATA_BIN)},
    {LBA_BATTLE_BROM_BIN, 902},
    {DISC_FILE(BATTLE_TITLE_BIN)},
    {0, 0},
};

static u8 g_DebugPaths[7][64];

void SysYamadaNop(void) {}

void SysYamadaNop2(void) {}

// Keeps a file path with the slashes turned around. Nothing calls it or reads the paths
void DebugSetPath(s32 slot, u8* path) {
    s32 i;
    u8 c;

    for (i = 0; i < LEN(g_DebugPaths[0]); i++) {
        c = path[i];
        if (c == '/') {
            c = '\\';
        }
        g_DebugPaths[slot][i] = c;
        if (c == 0) {
            break;
        }
    }
}

void SysLoadYamadaFile(s32 fileNo, void* dst, void (*cb)(void)) {
    SystemLoadFileBySector(g_YamadaTable[fileNo].loc, g_YamadaTable[fileNo].len, dst, cb);
}

void SystemCdWait(void) {
    while (SystemCdromReadChain()) {
    }
}

static void UnpackModule(void) { Unzip(PACK_ADDR, MODULE_ADDR); }

static inline void SysRunYamadaModule(s16 gameState) {
    void (*entry)(void);
    s32 fileNo;

    switch (gameState) {
    case GAMESTATE_BROM:
        entry = BROM_Main;
        fileNo = BATTLE_BROM;
        break;
    case GAMESTATE_BATTLE:
        entry = BATTLE_Main;
        fileNo = BATTLE_BATTLE;
        SysBattleSwirlInit();
        break;
    }
    SysLoadYamadaFile(fileNo, PACK_ADDR, UnpackModule);
    SystemCdWait();
    entry();
}

// Runs the battle or the debug menu that picks one
void SysRunBattleModules(void) { SysRunYamadaModule(g_GameState); }

s32 SysYamadaNop3(void) { return 0; }
