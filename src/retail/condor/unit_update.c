//! PSYQ=3.3
#include "anim_step.h"
#include "combat.h"

#define CONDOR_HEAL_AMOUNT (CONDOR_DATA + 0x1C)

// Whether a unit can meet others in a duel.
s16 CondorCanFight(CondorUnit* unit) {
    s32 aiType = unit->aiType;
    s16 can = 0;

    switch (aiType) {
    case CONDOR_AI_FIGHT:
    case CONDOR_AI_SHOOT:
    case CONDOR_AI_REPAIR:
    case CONDOR_AI_WORK:
    case CONDOR_AI_ENEMY:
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

    count = g_CondorFxShapes[0].count;
    tri = g_CondorFxShapes[0].tris;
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
            CondorStepUnitAnim(unit);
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
            if (unit->flags & CONDOR_UNIT_HURT) {
                CondorUpdateHitFlash(unit);
            }
        }
        if (unit->deadTimer != 0) {
            if (g_CondorDyingActive == 0) {
                if (unit->deadTimer == 0xFF) {
                    x = unit->pos.vx;
                    unit->deadTimer = 0x50;
                    g_CondorSoundCmd = CONDOR_SOUND_CHANNEL3;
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
                        if (unit->type == CONDOR_ENEMY && g_CondorOutcome == 0) {
                            g_CondorOutcome = CONDOR_WON;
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
        if (unit->type >= CONDOR_ENEMY) {
            if (enemyY >= unit->pos.vy) {
                enemyY = unit->pos.vy;
            }
        } else {
            y = unit->pos.vy + (unit->sight << 4);
            if (y >= deployY) {
                deployY = y;
            }
        }
        if (!(unit->flags & CONDOR_UNIT_DUEL)) {
            if (g_CondorUiState < 2 && g_CondorPauseFlag == 0) {
                unit->stepTimer -= g_CondorSpeedStep;
                if (unit->stepTimer == 0 || unit->stepTimer > 0xFEFF) {
                    unit->stepTimer = unit->stepReload;
                    CondorUpdateUnitAction(unit, i);
                }
            }
        } else {
            if (g_CondorUiState < 2 && g_CondorNotice == 0) {
                if (CondorIsFighter(unit)) {
                    CondorUpdateMeleeDuel(unit, i);
                }
            }
        }
        CondorStepUnitAnim(unit);
    }

    oldPct = g_CondorEnemyAdvance;
    if (enemyY <= 448) {
        g_CondorEnemyAdvance = 96;
    } else {
        g_CondorEnemyAdvance = 96 - (enemyY - 448) / 6;
    }
    if (g_CondorEnemyAdvance < 88 && oldPct >= 88) {
        g_CondorSoundCmd = CONDOR_SOUND_CHANNEL1;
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
            unit->flags &= 0xFF & ~CONDOR_UNIT_HURT;
            if (unit->anim != CONDOR_ANIM_ATTACK) {
                unit->anim = CONDOR_ANIM_WALK;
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
    unit->flags &= 0xFF & ~CONDOR_UNIT_HEALED;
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
        unit->flags &= 0xFF & ~CONDOR_UNIT_HEALED;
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
    if (flags & CONDOR_UNIT_HEALED) {
        CondorHealUnit(unit);
    }
    if (!(flags & (CONDOR_UNIT_HURT | CONDOR_UNIT_HEALED))) {
        CondorChooseUnitAction(unit, index);
    }
}

// A frame of the movement. The unit also gets lighter and darker again in some of them.
void CondorStepUnitAnim(CondorUnit* unit) {
    u16 light;
    u8* data;

    light = unit->flash & 0x1FF;
    if (unit->frameTimer != 0xFF) {
        data = (u8*)CONDOR_DATA;
        if (unit->frameTimer == 0) {
            if (CondorReadAnimStep(unit, data) & 0x80) {
                if (!(unit->flash & 0x200)) {
                    light += 16;
                    unit->flash = light;
                    if (light >= 0x1FF) {
                        unit->flash = 0x3FF;
                    }
                } else {
                    light -= 16;
                    unit->flash = light | 0x200;
                    if (light > 0xFEFF) {
                        unit->flash = 0;
                    }
                }
            }
        } else {
            unit->frameTimer--;
        }
    }
    unit->aimDir = unit->dir;
}
