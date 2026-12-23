//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 pad02[0x03];
    /* 0x05 */ u8 deadTimer;
    /* 0x06 */ u16 unitId;
    /* 0x08 */ u8 pad08[0x0B];
    /* 0x13 */ u8 aiType;
    /* 0x14 */ u8 pad14[0x02];
    /* 0x16 */ u8 deployBonus;
    /* 0x17 */ u8 pad17;
    /* 0x18 */ u16 stepTimer;
    /* 0x1A */ u16 stepReload;
    /* 0x1C */ u8 pad1C[0x2C];
    /* 0x48 */ u16 posX;
    /* 0x4A */ s16 posY;
    /* 0x4C */ u8 pad4C[0x2C];
} CondorUnit;

extern CondorUnit g_CondorUnits[];
extern s16 g_CondorDyingActive;
extern s16 g_CondorDyingIdx;
extern s16 g_CondorSoundCmd;
extern s32 g_CondorSoundParam1;
extern s32 g_CondorSoundParam2;
extern s16 g_CondorOutcome;
extern s32 g_CondorGameMode;
extern s16 g_CondorFlagD;
extern u16 g_CondorSpeedStep;
extern s16 g_CondorEndFlag;
extern s32 g_CondorFrontlinePct;
extern s32 g_CondorDeployLineY;

void CondorUpdateHitFlash(CondorUnit* unit);
void CondorSubmitSound(void);
void CondorBuildUnitMesh(CondorUnit* unit, s32 slot);
void CondorUpdateDeathDissolve(CondorUnit* unit);
void CondorUpdateUnitAction(CondorUnit* unit, s32 idx);
void CondorUpdateMeleeDuel(CondorUnit* unit, s32 idx);
void CondorStepEffectAnim(CondorUnit* unit);

s32 CondorUpdateAllUnits(void) {
    s32 i;
    CondorUnit* unit;
    s32 minEnemyY;
    s32 maxDeployY;
    s16 prevPct;

    minEnemyY = 0x400;
    maxDeployY = 0x1E0;
    unit = g_CondorUnits;

    for (i = 0; i < 40; unit++, i++) {
        if (unit->flags == 0) {
            continue;
        }
        if (unit->deadTimer == 0) {
            if (unit->flags & 0x10) {
                CondorUpdateHitFlash(unit);
            }
        }
        if (unit->deadTimer != 0) {
            if (g_CondorDyingActive == 0) {
                if (unit->deadTimer == 0xFF) {
                    u16 pan = unit->posX;
                    unit->deadTimer = 0x50;
                    g_CondorSoundCmd = 0x2A;
                    g_CondorSoundParam2 = 0x16;
                    g_CondorSoundParam1 = (pan & 0x1FF) >> 2;
                    CondorSubmitSound();
                    CondorBuildUnitMesh(unit, 0);
                    g_CondorDyingActive = 1;
                    g_CondorDyingIdx = i;
                }
            } else if (g_CondorDyingIdx == i) {
                if (unit->deadTimer != 0xFF) {
                    unit->deadTimer -= 2;
                    if (unit->deadTimer == 0) {
                        unit->deadTimer = 0;
                        unit->flags = 0;
                        g_CondorDyingIdx = -1;
                        g_CondorDyingActive = 0;
                        if (unit->unitId == 16 && g_CondorOutcome == 0) {
                            g_CondorOutcome = 1;
                        }
                    } else {
                        CondorUpdateDeathDissolve(unit);
                    }
                } else {
                    unit->deadTimer = 0x3C;
                }
            }
            continue;
        }

        if (unit->unitId >= 16) {
            if (minEnemyY >= unit->posY) {
                minEnemyY = unit->posY;
            }
        } else {
            s16 dep = unit->posY + (unit->deployBonus << 4);
            if (dep >= maxDeployY) {
                maxDeployY = dep;
            }
        }

        if ((unit->flags & 4) == 0) {
            if (g_CondorGameMode < 2 && g_CondorFlagD == 0) {
                unit->stepTimer -= g_CondorSpeedStep;
                if (unit->stepTimer == 0 || unit->stepTimer > 0xFEFF) {
                    unit->stepTimer = unit->stepReload;
                    CondorUpdateUnitAction(unit, i);
                }
            }
        } else {
            if (g_CondorGameMode < 2 && g_CondorEndFlag == 0) {
                s8 canDuel = 0;
                switch (unit->aiType) {
                    case 1:
                    case 2:
                    case 5:
                    case 6:
                    case 7:
                        canDuel = 1;
                        break;
                }
                if (canDuel) {
                    CondorUpdateMeleeDuel(unit, i);
                }
            }
        }

        CondorStepEffectAnim(unit);
    }

    prevPct = g_CondorFrontlinePct;
    if (minEnemyY <= 448) {
        g_CondorFrontlinePct = 96;
    } else {
        g_CondorFrontlinePct = 96 - (minEnemyY - 448) / 6;
    }

    if (g_CondorFrontlinePct < 88 && prevPct >= 88) {
        g_CondorSoundCmd = 0x28;
        g_CondorSoundParam1 = 0x40;
        g_CondorSoundParam2 = 0;
        CondorSubmitSound();
    }

    g_CondorDeployLineY = maxDeployY;
    if (maxDeployY >= 928) {
        g_CondorDeployLineY = 928;
    }
}
