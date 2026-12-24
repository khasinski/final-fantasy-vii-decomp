//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "battle/battle.h"
#include "main/main_private.h"

// Where each section of KERNEL.BIN goes. The names of the magics, limits and commands follow the item names.
void* g_KernelDataDst[9] = {
    g_KernelData.commands,
    g_KernelData.attacks,
    g_KernelData.items,
    g_KernelData.formations,
    g_ItemNames,
    g_KernelData.descriptionOffsets,
    g_KernelData.enemies,
    g_KernelData.characters,
    &g_KernelBattleText,
};

static u8 g_FontWidthTable[0x518];

static void UnpackInitialSavemap(void) {
    SysGzipSetDataBlock(PACK_ADDR);
    SysGzipPackDecompressNextBlock((u8*)&Savemap);
}

static void SysUnpackKernel(void) {
    u16 kind;

    SysGzipSetDataBlock(PACK_ADDR);
    while ((kind = SysGzipGetType()) != 0xFFFF) {
        SysGzipGetSize();
        SysGzipPackDecompressNextBlock(g_KernelDataDst[kind]);
    }
}

// Unpacks WINDOW.BIN: images go to VRAM, the font widths stay in RAM
static void SysUnpackWindow(void) {
    u16 type;

    SysGzipSetDataBlock(PACK_ADDR);
    while (1) {
        type = SysGzipGetType();
        if (type == 0xFFFF) {
            break;
        }
        switch (type) {
        case 0:
            SysGzipPackDecompressNextBlock(IMAGE_ADDR);
            SysLoadDrawSync();
            SysLoadUncompressImg(IMAGE_ADDR);
            break;
        case 1:
            SysGzipPackDecompressNextBlock(g_FontWidthTable);
            break;
        }
    }
}

void SysLoadKernel(void) {
    g_BattleSceneId = 0;
    g_FontWidths = g_FontWidthTable;
    SysYamadaNop();
    SysYamadaNop2();
    SysLoadYamadaFile(BATTLE_WINDOW, PACK_ADDR, SysUnpackWindow);
    SystemCdWait();
    SysLoadYamadaFile(BATTLE_KERNEL, PACK_ADDR, SysUnpackKernel);
    SystemCdWait();
}

// Loads the characters and items the game starts with
void SysLoadInitialSavemap(void) {
    SysLoadYamadaFile(BATTLE_SAVEDATA, PACK_ADDR, UnpackInitialSavemap);
    SystemCdWait();
    g_BattleMode.flags = 0;
}
