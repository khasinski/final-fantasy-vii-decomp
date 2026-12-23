//! PSYQ=3.3
#include "combat.h"

#define CONDOR_HEAL_AMOUNT (CONDOR_DATA + 0x1C)

// Whether a unit can meet others in a duel.
s16 CondorCanFight(CondorUnit* unit) {
    s32 aiType = unit->aiType;
    s16 can = 0;

    switch (aiType) {
    case 1:
    case 2:
    case 5:
    case 6:
    case 7:
        can = 1;
        break;
    }
    return can;
}

// The shape of a dead unit gets redder as it goes away.
void CondorUpdateDeathDissolve(CondorUnit* unit) {
    s32 i;
    s32 count;
    CondorFxTri* tri;

    count = g_CondorTerrainTris[0].count;
    tri = g_CondorTerrainTris[0].tris;
    for (i = 0; i < count; i++, tri++) {
        setRGB0(&tri->polys[g_CondorBufIdx], unit->deadTimer, 0, 0);
        setRGB1(&tri->polys[g_CondorBufIdx], unit->deadTimer, 0, 0);
        setRGB2(&tri->polys[g_CondorBufIdx], unit->deadTimer, 0, 0);
    }
}

void CondorUpdateUnitAnims(void) {
    CondorUnit* unit;
    s32 i;

    for (unit = g_CondorUnits, i = 0; i < CONDOR_FIGHTERS; i++, unit++) {
        if (unit->flags != 0) {
            CondorStepEffectAnim(unit);
        }
    }
}

// Moves all the units, takes the dead ones away one at a time, and finds how close the enemies are
// to the fort and how far the player can place soldiers. It never sets its result.
s32 CondorUpdateAllUnits(void) {
    s32 i;
    CondorUnit* unit;
    s32 enemyY;
    s32 deployY;
    s16 oldPct;
    s16 y;
    u16 x;

    enemyY = 0x400;
    deployY = 0x1E0;
    unit = g_CondorUnits;
    for (i = 0; i < CONDOR_FIGHTERS; unit++, i++) {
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
                    x = unit->pos.vx;
                    unit->deadTimer = 0x50;
                    g_CondorSoundCmd = 0x2A;
                    g_CondorSoundParam2 = 0x16;
                    g_CondorSoundParam1 = (x & 0x1FF) >> 2;
                    AkaoExec();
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
                        if (unit->type == 16 && g_CondorOutcome == 0) {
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
        if (unit->type >= 16) {
            if (enemyY >= unit->pos.vy) {
                enemyY = unit->pos.vy;
            }
        } else {
            y = unit->pos.vy + (unit->deployBonus << 4);
            if (y >= deployY) {
                deployY = y;
            }
        }
        if (!(unit->flags & 4)) {
            if (g_CondorUiState < 2 && g_CondorPauseFlag == 0) {
                unit->stepTimer -= g_CondorSpeedStep;
                if (unit->stepTimer == 0 || unit->stepTimer > 0xFEFF) {
                    unit->stepTimer = unit->stepReload;
                    CondorUpdateUnitAction(unit, i);
                }
            }
        } else {
            if (g_CondorUiState < 2 && g_CondorEndFlag == 0) {
                if (CondorIsFighter(unit)) {
                    CondorUpdateMeleeDuel(unit, i);
                }
            }
        }
        CondorStepEffectAnim(unit);
    }

    oldPct = g_CondorFrontlinePct;
    if (enemyY <= 448) {
        g_CondorFrontlinePct = 96;
    } else {
        g_CondorFrontlinePct = 96 - (enemyY - 448) / 6;
    }
    if (g_CondorFrontlinePct < 88 && oldPct >= 88) {
        g_CondorSoundCmd = 0x28;
        g_CondorSoundParam1 = 0x40;
        g_CondorSoundParam2 = 0;
        AkaoExec();
    }
    g_CondorDeployLineY = deployY;
    if (deployY >= 928) {
        g_CondorDeployLineY = 928;
    }
}

void CondorUpdateHitFlash(CondorUnit* unit) {
    if (unit->hitTimer != 0) {
        unit->hitTimer--;
        if (unit->hitTimer == 0) {
            unit->flags &= 0xEF;
            if (unit->anim != 2) {
                unit->anim = 1;
                CondorResetUnitAnim(unit);
            }
        }
    }
}

void CondorHealUnit(CondorUnit* unit) {
    s16 amount;
    s16 slot;
    s16 hp;

    amount = *(u16*)CONDOR_HEAL_AMOUNT;
    unit->flags &= 0xBF;
    slot = CondorFreePopup();
    if (slot != 0xFF) {
        g_CondorPopups[slot].timer = -0x7FFF;
        g_CondorPopups[slot].value = amount;
        g_CondorPopups[slot].x = unit->pos.vx;
        g_CondorPopups[slot].y = unit->pos.vy;
        CondorInitPopupDigits(slot, amount);
    }
    CondorPlayMenuSound(1);
    hp = unit->hp;
    hp += amount;
    if (hp >= unit->maxHp) {
        unit->flags &= 0xBF;
        hp = unit->maxHp;
    }
    unit->hp = hp;
    if (g_CondorCurUnit != -1) {
        CondorDrawUnitHpText();
    }
}

void CondorUpdateUnitAction(CondorUnit* unit, s32 index) {
    u16 flags;

    flags = unit->flags;
    if (flags & 0x40) {
        CondorHealUnit(unit);
    }
    if (!(flags & 0x50)) {
        CondorChooseUnitAction(unit, index);
    }
}

// A unit that has met another one gives and takes blows until they are apart again.
void CondorUpdateMeleeDuel(CondorUnit* unit, s32 index) {
    s16 result;
    if (CondorOverlapAt(unit, unit->owner) != -1) {
        if (unit->duelStep == 0) {
            if (g_CondorUnits[g_CondorUnits[index].owner].duelStep == 0) {
                unit->duelStep = 1;
            }
        } else if (g_CondorSubMode == 0) {
            result = CondorDuel(index, g_CondorUnits[index].owner);
            if (result == 1) {
                unit->duelStep = 0;
                unit->damage = 120;
            } else if (result == 2) {
                result = 0; // nothing reads it, but the original has this branch
            }
        }
    } else {
        unit->flags = 1;
        unit->owner = 0xFF;
        unit->duelStep = 0;
        unit->damage = 0;
        unit->pad2F = 0;
        if (unit->type < 16) {
            unit->dir = 0;
        } else {
            if (unit->pathPos & 0xFF) {
                unit->pathPos--;
            }
            CondorAdvancePath(unit);
        }
    }
}
