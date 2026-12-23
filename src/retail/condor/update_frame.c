//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 pad02[0x76];
} CondorUnit;

extern s32 g_CondorSubMode;
extern s16 g_CondorFlagD;
extern s32 g_CondorGameMode;
extern u16 g_CondorFrameTimer;
extern u16 g_CondorMinuteTimer;
extern s16 g_CondorSpawnPending;
extern s16 g_CondorEndFlag;
extern s32 g_CondorAllyCount;
extern s32 g_CondorEnemyCount;
extern s32 g_CondorFunds;
extern s16 g_CondorSoundCmd;
extern s32 g_CondorSoundParam1;
extern s32 g_CondorSoundParam2;
extern s16 g_CondorFlag3;
extern s16 g_CondorFlag4;
extern s16 g_CondorFlag5;
extern s32 g_CondorMode;
extern CondorUnit g_CondorUnits[];
extern s16 g_CondorOutcome;
extern s16 g_CondorUploadIconId;

void CondorSwapFrame(void);
void CondorCheckWaveSpawns(void);
void CondorSubmitSound(void);
s16 CondorSpawnPendingUnit(void);
void CondorUpdateAllUnits(void);
void CondorUpdateProjectiles(void);
void CondorStepEffectAnim(CondorUnit* unit);
void CondorStopBattleSfx(void);
void CondorStartDefeat(void);
void CondorUpdateInput(void);

void CondorUpdateFrame(void) {
    s32 i;
    CondorUnit* unit;

    CondorSwapFrame();
    switch (g_CondorSubMode) {
    case 2:
    case 3:
    case 7:
    case 8:
    case 16:
        break;
    default:
        if ((g_CondorFlagD | g_CondorSubMode) == 0 && g_CondorGameMode < 2) {
            g_CondorFrameTimer++;
            if (g_CondorFrameTimer >= 3600) {
                g_CondorFrameTimer = 0;
                g_CondorMinuteTimer++;
            }
            CondorCheckWaveSpawns();
            if (g_CondorSpawnPending != 0) {
                g_CondorSpawnPending = 0;
                if (g_CondorSubMode == 0 && g_CondorEndFlag == 0) {
                    if (g_CondorAllyCount < 21) {
                        g_CondorSoundCmd = 0x29;
                        g_CondorSoundParam1 = 0x40;
                        g_CondorSoundParam2 = 0;
                        CondorSubmitSound();
                        if (CondorSpawnPendingUnit() == 1) {
                            g_CondorFlag3 = 1;
                            g_CondorFlag5 = 1;
                            g_CondorFlag4 = 1;
                            g_CondorFlagD = 0;
                        }
                    } else {
                        g_CondorSoundCmd = 0x2B;
                        g_CondorSoundParam1 = 0x40;
                        g_CondorSoundParam2 = 3;
                        CondorSubmitSound();
                    }
                }
            }
        }
        if (g_CondorSubMode != 9 && g_CondorEndFlag == 0) {
            if (g_CondorMode != 1) {
                CondorUpdateAllUnits();
                CondorUpdateProjectiles();
            } else {
                unit = g_CondorUnits;
                for (i = 0; i < 40; i++, unit++) {
                    if (unit->flags != 0) {
                        CondorStepEffectAnim(unit);
                    }
                }
            }
        }
        break;
    }

    if (g_CondorSubMode == 0) {
        if (g_CondorEndFlag == 0 && g_CondorMode != 1) {
            if (g_CondorEnemyCount == 0 && g_CondorOutcome == 0) {
                g_CondorOutcome = 1;
            }
            if (g_CondorAllyCount == 0 && g_CondorOutcome == 0 && (u32)g_CondorFunds < 400) {
                g_CondorOutcome = 2;
            }
        }
        if (g_CondorSubMode == 0 && g_CondorEndFlag == 0) {
            if (g_CondorOutcome == 1) {
                u8* base;
                u32 size;

                CondorStopBattleSfx();
                base = (u8*)0x80188000;
                size = *(u32*)0x80188004;
                g_CondorUploadIconId = 2;
                if (size & 3) {
                    size &= ~3;
                    size += 4;
                }
                g_CondorSoundCmd = 0x10;
                g_CondorSoundParam1 = (s32)(base + size);
                CondorSubmitSound();
                g_CondorSubMode = 12;
            }
            if (g_CondorOutcome == 2) {
                CondorStartDefeat();
            }
        }
    }

    CondorUpdateInput();
}
