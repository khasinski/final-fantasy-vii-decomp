//! PSYQ=3.3

#include <common.h>
#include <libgpu.h>
#include <libetc.h>

typedef struct {
    /* 0x00 */ s16 cmd;
    /* 0x02 */ u16 pad02;
    /* 0x04 */ s32 param1;
    /* 0x08 */ s32 param2;
} CondorSoundCmd;

typedef struct {
    /* 0x000 */ u8 pad000[0xB7C];
    /* 0xB7C */ s32 funds;
    /* 0xB80 */ u8 padB80[0xCE];
    /* 0xC4E */ u8 allyCount;
    /* 0xC4F */ u8 enemiesDefeated;
    /* 0xC50 */ u8 winFlag;
    /* 0xC51 */ u8 padC51[2];
    /* 0xC53 */ u8 enemyCount;
} CondorSaveBlock;

extern u8 g_CondorSaveStageId;
extern u8 g_CondorSaveUnitInit;
extern s32 g_CondorSaveFunds;
extern CondorSaveBlock g_CondorSaveBlock;
extern s16 g_CondorMaxWait;
extern s32 g_CondorMode;
extern s16 g_CondorStageId;
extern s32 g_CondorResult;
extern s16 g_CondorUnitInit;
extern s32 g_CondorFunds;
extern CondorSoundCmd g_CondorSoundCmd;
extern u8 g_CondorPadBufA[];
extern u8 g_CondorPadBufB[];
extern s32 g_CondorAllyCount;
extern s32 g_CondorEnemyCount;
extern s32 g_CondorEnemyTotal;

void CondorLoadStageAssets(s32 x, s32 y, s32 flag);
void CondorInitStageUnits(void);
void CondorInitHudSprites(void);
void CondorSubmitSound(void);
s16 CondorPollInput(u8* bufA, u8* bufB);
void CondorRunFrame(s16 input);

void CondorMainLoop(void) {
    s32 running;
    u32 akbSize;
    CondorSaveBlock* save;

    g_CondorMaxWait = 10;
    g_CondorMode = 1;
    save = &g_CondorSaveBlock;
    g_CondorStageId = g_CondorSaveStageId;
    if (g_CondorStageId >= 7) {
        g_CondorStageId = 0;
    }
    g_CondorResult = 0;
    g_CondorUnitInit = g_CondorSaveUnitInit;
    g_CondorFunds = g_CondorSaveFunds;

    CondorLoadStageAssets(160, 120, 1);
    CondorInitStageUnits();
    CondorInitHudSprites();

    akbSize = *(u32*)0x8018800C;
    if (akbSize & 3) {
        akbSize &= ~3;
        akbSize += 4;
    }
    g_CondorSoundCmd.cmd = 0x10;
    g_CondorSoundCmd.param1 = (s32)((u8*)0x80188000 + akbSize);
    CondorSubmitSound();

    running = 1;
    while (running != 0) {
        CondorRunFrame(CondorPollInput(g_CondorPadBufA, g_CondorPadBufB));
        if (g_CondorResult >= 4) {
            running = 0;
        }
    }

    DrawSync(0);
    SetDispMask(0);

    save->allyCount = g_CondorAllyCount;
    save->enemyCount = g_CondorEnemyCount;
    save->enemiesDefeated = g_CondorEnemyTotal - g_CondorEnemyCount;
    save->winFlag = (g_CondorResult == 4);
    save->funds = g_CondorFunds;
}
