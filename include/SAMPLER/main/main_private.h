#include <game.h>
#include "unzip.h"

// Where the packed files and the modules go
#define PACK_ADDR ((u8*)0x80160000)
#define IMAGE_ADDR ((u8*)0x80180000)
#define MODULE_ADDR ((u8*)0x800A0000)

// g_VSyncRenderMode: what the VSync callback draws while a module loads
typedef enum {
    VSYNC_RENDER_NONE,
    VSYNC_RENDER_FIELD,
    VSYNC_RENDER_BATTLE,
    VSYNC_RENDER_SWIRL,
    VSYNC_RENDER_BATTLE_RESULT,
} VSyncRenderMode;

// font widths, from WINDOW.BIN

typedef struct {
    u16 keys;
    u16 prev;
    u16 pressed;
    u16 repeat;
} BattlePad;

extern u16 g_Pad0KeysPrev;
extern volatile u16 g_Pad1Keys;
extern u16 g_Pad1KeysPrev;
extern u16 g_Pad1KeysPressed;
extern u16 g_Pad1KeysRepeat;
extern BattlePad g_Pad0BattleKeys;
extern BattlePad g_Pad1BattleKeys;

// Entry points of the modules loaded over each other
void FIELD_Main(void);
void BROM_Main(void);
void BATTLE_Main(void);

// Drawn from the VSync callback
void FieldVSyncDraw(void);
void BattleVSyncDraw(void);

// swirl.c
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
void DebugDrawString(void);

// menu.c
void SysMenuRunBattleResult(void);
void SysMenuDrawBattleResult(void);
void SysMenuInitBattleResult(void);

// The texts of KERNEL.BIN
typedef struct {
    u16 offsets[128];
    u8 text[1];
} KernelBattleText;

extern KernelBattleText g_KernelBattleText;
extern u8 g_ItemNames[][10];
