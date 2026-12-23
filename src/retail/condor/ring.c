//! PSYQ=3.3
#include "condor.h"

// Which of the soldiers is in front at an angle.
static inline s16 CondorRingPlace(s16 value) {
    s16 angle;
    s16 place;

    angle = value;
    if (angle == 0) {
        place = 0;
    } else {
        place = angle / g_CondorRingSlice;
    }
    if (angle == g_CondorRingCount) {
        place = 0;
    }
    return place;
}

static inline void CondorClearRing(void) {
    CondorUnit* unit;
    s32 i;

    unit = &g_CondorUnits[CONDOR_RING];
    for (i = 0; i < g_CondorRingCount; i++, unit++) {
        unit->flags = 0;
    }
}

// Turns the ring of soldiers and hires the one in front. The original has one variable for
// the angle and for the index of the first loop.
void CondorUpdateRing(void) {
    CondorUnit* unit;
    u16 spin;
    s16 angle;
    s16 from;
    s16 place;
    s16 first;

    first = CONDOR_RING;
    unit = &g_CondorUnits[CONDOR_RING];
    g_CondorMarkSpin += 16;
    spin = g_CondorSoldierSpin += 32;
    for (angle = 0; angle < g_CondorRingCount; angle++, unit++) {
        unit->angle.vy = spin;
    }
    g_CondorUnits[CONDOR_RING_MARKS].angle.vy = g_CondorUnits[CONDOR_RING_MARKS + 1].angle.vy =
        g_CondorUnits[CONDOR_RING_MARKS + 2].angle.vy = -g_CondorMarkSpin;

    if (g_CondorPadHeld & PADLleft) {
        g_CondorRingTurn = -48;
    }
    if (g_CondorPadHeld & PADLright) {
        g_CondorRingTurn = 48;
    }
    if (g_CondorRingTurn != 0) {
        if ((g_CondorPadHeld & (PADLright | PADLleft)) == 0) {
            if (g_CondorRingTurn > 0) {
                angle = g_CondorAimAngle & 0xFFF;
                from = CondorRingPlace(angle);
                if (from != CondorRingPlace((angle + g_CondorRingTurn) & 0xFFF)) {
                    g_CondorRingTurn = (from + 1) * g_CondorRingSlice - angle;
                    g_CondorAimAngle += g_CondorRingTurn;
                    g_CondorRingAngle.vy += g_CondorRingTurn;
                    g_CondorRingTurn = 0;
                } else {
                    g_CondorAimAngle += g_CondorRingTurn;
                    g_CondorRingAngle.vy += g_CondorRingTurn;
                }
            } else {
                angle = g_CondorAimAngle & 0xFFF;
                from = CondorRingPlace(angle);
                if (from == CondorRingPlace((angle + g_CondorRingTurn) & 0xFFF)) {
                    g_CondorAimAngle += g_CondorRingTurn;
                    g_CondorRingAngle.vy += g_CondorRingTurn;
                } else {
                    if (from != 0) {
                        g_CondorRingTurn = -(angle % g_CondorRingSlice);
                        g_CondorAimAngle += g_CondorRingTurn;
                        g_CondorRingAngle.vy += g_CondorRingTurn;
                    } else {
                        g_CondorAimAngle = 0;
                        g_CondorRingAngle.vy = 0;
                    }
                    g_CondorRingTurn = 0;
                }
            }
        } else {
            g_CondorAimAngle += g_CondorRingTurn;
            g_CondorRingAngle.vy += g_CondorRingTurn;
        }
    }

    place = (g_CondorAimAngle & 0xFFF) / g_CondorRingSlice;
    if (place == g_CondorRingCount) {
        place = 0;
    }
    if (place != g_CondorRingFront) {
        g_CondorRingFront = place;
        g_AkaoCmd.opcode = CONDOR_SOUND_CHANNEL1;
        g_CondorSoundParam1 = 0x40;
        g_CondorSoundParam2 = 1;
        AkaoExec();
        place += g_CondorListTop;
        if (place >= g_CondorRingCount) {
            place -= g_CondorRingCount;
        }
        CondorUploadName(g_CondorRingKinds[place], g_CondorPlacedSlot + 1);
        CondorDrawKindInfo(g_CondorRingKinds[place]);
    }
    if ((g_CondorPadHeld & (PADLright | PADLleft)) == 0) {
        g_CondorUnits[first + place].angle.vy = 0;
        switch (g_CondorRingKinds[place]) {
        case CONDOR_ATTACKER:
        case CONDOR_DEFENDER:
        case CONDOR_SHOOTER:
            g_CondorRingInfo = g_CondorRingKinds[place] - 1;
            break;
        default:
            g_CondorRingInfo = 0;
            break;
        }
    } else {
        g_CondorRingInfo = 0;
    }

    if (g_CondorPadPressed & PADRright) {
        if (g_CondorRingKinds[place] != 9 && (u32)g_CondorFunds >= g_CondorUnitCost) {
            CondorClearRing();
            if (g_CondorBattleState == CONDOR_BATTLE_PLACING) {
                g_CondorUploadTextId = 12;
            }
            CondorSpawnAllyUnit(g_CondorRingKinds[place]);
            CondorUpdateUnitCounts();
        } else {
            g_AkaoCmd.opcode = CONDOR_SOUND_CHANNEL4;
            g_CondorSoundParam1 = 0x40;
            g_CondorSoundParam2 = 3;
            AkaoExec();
        }
    }
    if (g_CondorPadPressed & PADRdown) {
        g_AkaoCmd.opcode = CONDOR_SOUND_CHANNEL4;
        g_CondorSoundParam1 = 0x40;
        g_CondorSoundParam2 = 4;
        AkaoExec();
        CondorClearRing();
        if (g_CondorBattleState == CONDOR_BATTLE_PLACING) {
            g_CondorUploadTextId = 12;
        }
        g_CondorNextPhase = CONDOR_LIGHT_FULL;
        g_CondorBufDirty0 = g_CondorBufDirty1 = 1;
        g_CondorPauseFlag = 0;
        g_CondorSubMode = CONDOR_MODE_BATTLE;
    }
}
