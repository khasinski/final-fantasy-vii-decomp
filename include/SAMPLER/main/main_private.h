#ifndef MAIN_PRIVATE_H
#define MAIN_PRIVATE_H

#include <game.h>
#include "unzip.h"

#define PACK_ADDR ((u8*)0x80160000)  // packed files of the BATTLE directory
#define IMAGE_ADDR ((u8*)0x80180000) // unpacked images of WINDOW.BIN and TITLE.BIN
#define MODULE_ADDR ((u8*)0x800A0000)

// BIOS calls for returning to the demo disc menu and opening the debug console.
void _96_init(void);
s32 LoadExec(char* name, u32 stack, u32 stackSize);
void AddSIO(void);
void DelSIO(void);

extern u16 g_Pad0KeysPrev;
extern volatile u16 g_Pad1Keys;
extern u16 g_Pad1KeysPrev;
extern u16 g_Pad1KeysPressed;
extern u16 g_Pad1KeysRepeat;
extern BattlePad g_Pad0BattleKeys;

void ClearFieldMemory(void);

// Entry points of the modules loaded over each other
void FIELD_Main(void);
void BROM_Main(void);
void BATTLE_Main(void);

// Drawn from the VSync callback
void FieldVSyncDraw(void);
void BattleVSyncDraw(void);

// swirl.c
void SysBattleSwirlInit(void);
void SysBattleSwirlRender(void);

// yamada.c
void SysYamadaNop(void);
void SysYamadaNop2(void);
void SysLoadYamadaFile(s32 fileNo, void* dst, void (*cb)(void));
void SystemCdWait(void);
void SysRunBattleModules(void);

// results.c
s32 SysResultsExpUpdate(void);
void SysAddBattleEarnedItems(void);

// debug.c
void DebugPrintf(char* fmt, ...);
void DebugPrintfTo(s32 unused, char* fmt, ...);
void DebugConsoleOpen(void);
void DebugConsoleClose(void);

// btlrand.c
void SysInitRndTablePos(void);

// kernload.c
void SysLoadKernel(void);
void SysLoadInitialSavemap(void);

// btlinit.c
void SysLoadDrawSync(void);

// gzipbin.c
u16 SysGzipGetSize(void);

// debugtext.c
void DebugSetTextPos(s16 x, s16 y);
void DebugDrawString(const char* text, s32 unused); // empty in this version

// menu.c
void SysMenuRunBattleResult(void);
void SysMenuDrawBattleResult(void);

// The battle messages of KERNEL.BIN
typedef struct {
    u16 offsets[128];
    u8 text[1];
} KernelBattleText;

extern KernelBattleText g_KernelBattleText;
extern u8 g_ItemNames[][10];

#endif
