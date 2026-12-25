//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"

void BattleInitDisplayNoop(void);

DB g_db[2];
volatile u8 g_BattlePaused = 0;
volatile u8 g_SavemapBusy = 0;
u16 g_BattleMenuLimitReadyMask = 0;
u8 g_BattleMenuFlags[4] = {0, 0, 0, 0}; // unused
s32 g_BattleMenuLastDbIndex = -1;
s32 g_BattleMenuDbIndex = 0;
volatile s32 g_BattleMenuFrameCount = 0;
s32 g_BattleEventLogCount = 0;
s32 g_BattleEventVectorCount = 0;
u8 g_BattleVsyncMode = 2;
s32 g_BattleVsyncCount = 0; // unused
OT_TYPE g_BattleWidgetOt[2][64];
OT_TYPE g_TargetCursorOt[2][2];
s32 g_BattleDebugDumpFrames;
BattleEventVector g_BattleEventVectors[128];
s32 g_BattleEventLog[128];
DR_ENV g_BattleWidgetDrEnv;
DR_ENV g_BattleSceneDrEnvs[2][4];

// unused
static s32 BattleAbs32(s32 value) { return value < 0 ? -value : value; }

// unused
static void BattleEventLogClear(void) { g_BattleEventLogCount = 0; }

// The log starts again with every frame, but nothing reads it.
void BattleEventLogPush(s32 value) { g_BattleEventLog[g_BattleEventLogCount++] = value; }

// unused
static void BattleEventLogPushVector(SVECTOR* vector, s32 value) {
    s32 n = g_BattleEventVectorCount;

    g_BattleEventVectors[n].value = value;
    g_BattleEventVectors[n].x = vector->vx;
    g_BattleEventVectors[n].y = vector->vy;
    g_BattleEventVectors[n].z = vector->vz;
    g_BattleEventVectors[n].w = vector->pad;
    g_BattleEventVectorCount = n + 1;
}

void BattleSetVsyncMode(u8 mode) { g_BattleVsyncMode = mode; }

// Returns no value, and the caller does not use one.
void BattleFlipDoubleBuffer(void) {
    DrawSync(0);
    VSync(g_BattleVsyncMode);
    // flip to the other of the two DB buffers
    g_cDb = (g_cDb == &g_db[0]) ? &g_db[1] : &g_db[0];
    g_dbIndex ^= 1;
}

static void BattleTriggerSoundCommand(u16 command) {
    g_AkaoCmd.opcode = command;
    g_AkaoCmd.params[0] = command;
    g_AkaoCmd.params[1] = command;
    AkaoExec();
}

// The battle goes on if the player has paused it: g_SavemapBusy is the pause flag of the battle.
void BattleEndPause(void) {
    if (g_SavemapBusy) {
        BattleTriggerSoundCommand(AKAO_RESUME_ALL);
    }
    g_SavemapBusy = 0;
}

#define FINISHED_DB (g_dbIndex == 0 ? &g_db[1] : &g_db[0])

// Called on every VSync. When the battle has finished a frame, starts drawing it and shows the one before. The
// menu is redrawn every time: BreakDraw stops the GPU so the menu can go ahead of the scene.
s32 BattleMenuVsyncUpdate(void) {
    s32 brk;

    if (g_BattleMenuLastDbIndex != g_dbIndex) {
        PutDispEnv(&g_cDb->disp);
        PutDrawEnv(&g_cDb->draw);
        ClearImage(&g_cDb->draw.clip, g_cDb->draw.r0, g_cDb->draw.g0, g_cDb->draw.b0);
        DrawOTag((OT_TYPE*)&FINISHED_DB->otStage[0]); // drawn twice
        DrawOTag((OT_TYPE*)&FINISHED_DB->otStage[0]);
        DrawOTag((OT_TYPE*)&FINISHED_DB->otStage[1]);
        DrawOTag((OT_TYPE*)&FINISHED_DB->ot[LEN(g_db[0].ot) - 1]);
        DrawOTag((OT_TYPE*)&FINISHED_DB->otFront[LEN(g_db[0].otFront) - 1]);
        DrawOTag((OT_TYPE*)&FINISHED_DB->otBanner[0]);
        DrawOTag((OT_TYPE*)&FINISHED_DB->otScreen[0]);
        DebugTextDraw();
        BattleInitDisplayNoop();
        g_BattleMenuLimitReadyMask = g_BattleData.limitReadyMask;
        BattleTargetCursorReset();
        g_BattleEventLogCount = 0;
    }
    g_BattleMenuDbIndex ^= 1;
    BattleMenuResetPrimBuffer();
    SetDrawEnv(&g_BattleSceneDrEnvs[g_BattleMenuDbIndex][0], &g_db[g_dbIndex].draw);
    SetDrawEnv(&g_BattleSceneDrEnvs[g_BattleMenuDbIndex][1], &g_db[g_dbIndex].draw);
    ClearOTag(g_TargetCursorOt[g_BattleMenuDbIndex], LEN(g_TargetCursorOt[0]));
    ClearOTag(g_BattleWidgetOt[g_BattleMenuDbIndex], LEN(g_BattleWidgetOt[0]));
    brk = BreakDraw();
    if (brk != -1) {
        BattleTargetCursorUpdate(g_TargetCursorOt[g_BattleMenuDbIndex]);
        while (IsIdleGPU(1)) {
        }
        ContinueDraw(g_TargetCursorOt[g_BattleMenuDbIndex], brk);
    }
    SetDefDrawEnv(&g_BattleWidgetDrawEnv, 0, BATTLE_MENU_Y(g_dbIndex), BATTLE_SCREEN_WIDTH, BATTLE_MENU_HEIGHT);
    g_BattleWidgetDrawEnv.dfe = 1;
    g_BattleWidgetDrawEnv.isbg = 1;
    SetDrawEnv(&g_BattleWidgetDrEnv, &g_BattleWidgetDrawEnv);
    AddPrim(g_BattleWidgetOt[g_BattleMenuDbIndex], &g_BattleWidgetDrEnv);
    BattleMenuDrawActiveWidgets(&g_BattleWidgetOt[g_BattleMenuDbIndex][1]);
    brk = BreakDraw();
    if (brk != -1) {
        while (IsIdleGPU(1)) {
        }
        ContinueDraw(g_BattleWidgetOt[g_BattleMenuDbIndex], brk);
    }
    InputUpdateKeyStates();
    if (g_BattleMenuLastDbIndex != g_dbIndex) {
        g_BattleMenuLastDbIndex = g_dbIndex;
        InputUpdateBattleKeyStates();
        // Circle on the second pad steps a paused battle
        if (g_BattlePaused && g_SavemapBusy &&
            ((g_Pad1BattleKeys.pressed & PAD_CIRCLE) || (g_Pad1BattleKeys.repeat & PAD_CIRCLE))) {
            g_BattlePaused = 0;
        } else {
            g_BattlePaused = g_SavemapBusy;
        }
    }
    if (!g_SavemapBusy) {
        BattleMenuUpdate();
    }
    g_BattleMenuFrameCount += 1;
    return g_BattleMenuFrameCount;
}

// The scene gets the picture above the menu strip, less 8 lines at the top.
void BattleInitDisplay(s32 w, s32 h, s32 screenZ, u8 r, u8 g, u8 b) {
    InitGeom();
    SetGeomOffset(w / 2, h / 2);
    SetGeomScreen(screenZ);
    SetDefDrawEnv(&g_db[0].draw, 0, 0, BATTLE_SCREEN_WIDTH, 472);
    g_db[0].draw.isbg = 1;
    g_db[0].draw.dfe = 1;
    PutDrawEnv(&g_db[0].draw);
    VSync(0);
    SetDefDrawEnv(&g_db[0].draw, 0, 0, w, h - BATTLE_MENU_HEIGHT);
    SetDefDrawEnv(&g_db[1].draw, 0, 240, w, h - BATTLE_MENU_HEIGHT);
    SetDefDispEnv(&g_db[0].disp, 0, 240, w, h);
    SetDefDispEnv(&g_db[1].disp, 0, 0, w, h);
    g_db[0].draw.clip.y += 8;
    g_db[0].draw.clip.h -= 8;
    g_db[1].draw.clip.y += 8;
    g_db[1].draw.clip.h -= 8;
    g_db[0].draw.isbg = g_db[1].draw.isbg = 0;
    g_db[0].draw.dfe = g_db[1].draw.dfe = 0;
    g_db[0].draw.dtd = g_db[1].draw.dtd = 1;
    g_db[0].draw.r0 = r;
    g_db[1].draw.r0 = r;
    g_db[0].draw.g0 = g;
    g_db[0].draw.b0 = b;
    g_db[1].draw.g0 = g;
    g_db[1].draw.b0 = b;
}

void BattleInitDisplayNoop(void) {}

// Unused. Shows the start of the item list on every 60th call, or at once if `force` is set.
void BattleDebugDumpItems(s32 force) {
    if (g_BattleDebugDumpFrames++ % 60 == 0 || force) {
        DebugHexDump(g_BattleItemList, 16);
    }
}
