//! PSYQ=3.3 CC1=2.6.3 G=0 COMM=true

#include "main/main_private.h"
#include <libcd.h>
#include "main/cd.h"
#include <kernel.h>
#include <libapi.h>
#include <libetc.h>
#include <libspu.h>
#include "disc_files.h"

#define FIELD_SIZE 33438 // the file on this disc has 33436
#define FIELD_PACKED_ADDR ((u8*)0x80180000)

#define INSTR_ALL_ADDR ((void*)0x800F0000)
#define INSTR_DAT_ADDR ((void*)0x801B8000)
#define SOUND_EFFECT_ADDR ((void*)0x801B0000)

void _96_init(void);
s32 LoadExec(char* name, u32 stack, u32 stackSize);

// Loads the field and runs it until a battle starts or the game is over
static void HandleField(void) {
    SystemLoadFileBySector(LBA_NARITA_FIELD_BIN, FIELD_SIZE, FIELD_PACKED_ADDR, NULL);
    while (SystemCdromReadChain()) {
    }
    Unzip(FIELD_PACKED_ADDR, MODULE_ADDR);
    FIELD_Main();
}

static void RunBattle(void) {
    g_BattleSceneId = g_FieldState.eventCmdParam;
    SysRunBattleModules();
}

static void VSyncCallbackFunc(void) {
    switch (g_VSyncRenderMode) {
    case VSYNC_RENDER_FIELD:
        FieldVSyncDraw();
        break;
    case VSYNC_RENDER_BATTLE:
        BattleVSyncDraw();
        break;
    case VSYNC_RENDER_SWIRL:
        SysBattleSwirlRender();
        break;
    case VSYNC_RENDER_BATTLE_RESULT:
        SysMenuDrawBattleResult();
        break;
    case VSYNC_RENDER_NONE:
        break;
    }
    g_VSyncFlag = 1;
}

static void SysInitBase() { // the caller passes four numbers that are not read
    StopCallback();
    ResetCallback();
    ResetGraph(0);
    SpuInit();
    g_VSyncRenderMode = VSYNC_RENDER_NONE;
    VSyncCallback(VSyncCallbackFunc);
    PadInit(0);
    SetGraphDebug(0);
    SetDispMask(0);
    InitGeom();
}

void main(void) {
    RECT rect = {0, 0, 480, 472};

    SysInitBase(160, 120, 128, 0);
    SysCdromInit();
    SystemLoadFileBySector(LBA_SOUND_INSTR_ALL, SIZE_SOUND_INSTR_ALL, INSTR_ALL_ADDR, NULL);
    while (SystemCdromReadChain()) {
    }
    SystemLoadFileBySector(LBA_SOUND_EFFECT, SIZE_SOUND_EFFECT, SOUND_EFFECT_ADDR, NULL);
    while (SystemCdromReadChain()) {
    }
    SystemLoadFileBySector(LBA_SOUND_INSTR_DAT, SIZE_SOUND_INSTR_DAT, INSTR_DAT_ADDR, NULL);
    while (SystemCdromReadChain()) {
    }
    AkaoStart(INSTR_ALL_ADDR, INSTR_DAT_ADDR);
    AkaoLoadEffect(SOUND_EFFECT_ADDR);
    SysLoadKernel();
    do {
        ClearImage(&rect, 0, 0, 0);
        ClearFieldMemory();
        SysLoadInitialSavemap();
        g_PrevGameState = GAMESTATE_NONE;
        g_GameState = GAMESTATE_FIELD;
        do {
            switch (g_GameState) {
            case GAMESTATE_FIELD:
                HandleField();
                g_PrevGameState = GAMESTATE_FIELD;
                g_GameState = GAMESTATE_BATTLE;
                break;
            case GAMESTATE_BATTLE:
            case GAMESTATE_BROM:
                RunBattle();
                g_PrevGameState = GAMESTATE_BATTLE;
                g_GameState = GAMESTATE_FIELD;
                break;
            }
        } while (!(g_BattleMode.flags & BATTLE_LOST) && g_FieldState.eventCmd != EVTCMD_GAME_OVER);
    } while (!(g_BattleMode.flags & BATTLE_LOST) && g_FieldState.eventCmd != EVTCMD_GAME_OVER);
    // back to the menu of the disc
    g_AkaoCmd.opcode = AKAO_STOP_MUSIC;
    AkaoExec();
    SetDispMask(0);
    VSync(60);
    ResetGraph(1);
    CdFlush();
    PadStop();
    StopCallback();
    ResetCallback();
    _96_remove();
    _96_init();
    LoadExec("cdrom:\\SCUS_949.61;1", 0x801FFF00, 0);
}
