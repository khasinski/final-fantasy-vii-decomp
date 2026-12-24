//! PSYQ=3.3 CC1=2.6.3

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"

// FieldEncounters.rate: the danger grows slower with a higher rate.
#define ENCOUNTERS_ENABLED(x) ((x) & 1)
#define ENCOUNTER_RATE(x) (((x) & 0xFF00) >> 8)
// Chance out of 64. Bug: the shift keeps the sign, so a chance of 32 or more turns into 224 or more in the u8 sum.
#define ENCOUNTER_PROB(x) ((x) >> 10)
#define ENCOUNTER_MASTERED_PROB(x) ((x) >> 11) // Half the chance if player has equipped mastered Pre-emptive materia.
// Encounters that put the party at a disadvantage
#define ADD_AMBUSH_PROB(prob, encounter)                                                                               \
    if (!PREEMPTIVE_MASTERED(g_PreemptiveRate)) {                                                                      \
        prob += ENCOUNTER_PROB(encounter);                                                                             \
    } else {                                                                                                           \
        prob += ENCOUNTER_MASTERED_PROB(encounter);                                                                    \
    }
#define ENCOUNTER_ID(x) ((x) & 0x3FF)

static u8 FieldGetRandomU8FromList(void) {
    g_FieldStepId++;
    if (!g_FieldStepId) {
        g_FieldStepOffset += 13;
    }
    return g_RandomTable[g_FieldStepId] - g_FieldStepOffset;
}

static u8 FieldGetNextRandomU8(void) {
    g_EncounterRandomIndex++;
    return g_RandomTable[g_EncounterRandomIndex];
}

void FieldBattleCheck(void) {
    u8 rand;
    s32 i;
    u8 prob;
    FieldEncounters* encTable;

    if (!g_FieldState.encounterTableId) {
        encTable = &g_FieldEncounters[0];
    } else {
        encTable = &g_FieldEncounters[1];
    }

    // Check once every eight calls.
    g_EncounterCheckTimer += 32;
    if (g_EncounterCheckTimer) {
        return;
    }

    // Increase HP for party members that have the Cat's Bell accessory.
    SysUpdateCatsBell();

    Savemap.memory_bank_4[STEP_COUNTER]++;
    if (!Savemap.memory_bank_4[STEP_COUNTER] && Savemap.memory_bank_4[STEP_COUNTER + 1] != 255) {
        Savemap.memory_bank_4[STEP_COUNTER + 1]++;
    }
    if (!ENCOUNTERS_ENABLED(encTable->rate) || g_FieldMoviePlaying || g_FieldState.battlesDisabled) {
        return;
    }

    g_EncounterDanger += g_FieldEntity[g_PlayerModelId].MoveSpeed / ENCOUNTER_RATE(encTable->rate);

    // Do we get a pre-emptive encounter?
    rand = FieldGetRandomU8FromList();
    if (rand < PREEMPTIVE_CHANCE(g_PreemptiveRate)) {
        g_BattleModeFlags = EVENT_BATTLE_PREEMPTIVE;
    } else {
        g_BattleModeFlags = 0;
    }

    // Do we get an encounter?
    rand = FieldGetRandomU8FromList();
    if (rand >= ((u32)(g_EncounterDanger * g_EncounterRate) >> 12)) {
        return;
    }

    StopFieldMapPreload();
    g_FieldState.eventCmd = EVTCMD_ENTERING_BATTLE;
    g_EncounterTriggered = 1;

    // Checking special encounters.
    prob = 0;
    rand = FieldGetNextRandomU8() >> 2;
    // Back attack 1.
    ADD_AMBUSH_PROB(prob, encTable->special[0]);
    if (rand < prob) {
        g_FieldState.eventCmdParam = ENCOUNTER_ID(encTable->special[0]);
        g_BattleModeFlags = 0;
        return;
    }
    // Back attack 2.
    ADD_AMBUSH_PROB(prob, encTable->special[1]);
    if (rand < prob) {
        g_FieldState.eventCmdParam = ENCOUNTER_ID(encTable->special[1]);
        g_BattleModeFlags = 0;
        return;
    }
    // Attack enemy from both sides.
    prob += ENCOUNTER_PROB(encTable->special[2]);
    if (rand < prob) {
        g_FieldState.eventCmdParam = ENCOUNTER_ID(encTable->special[2]);
        return;
    }
    // Attacked from both sides.
    ADD_AMBUSH_PROB(prob, encTable->special[3]);
    if (rand < prob) {
        g_FieldState.eventCmdParam = ENCOUNTER_ID(encTable->special[3]);
        return;
    }

    // Did not get special encounter, checking regular encounters.
    prob = 0;
    rand = FieldGetNextRandomU8() >> 2;
    g_FieldState.eventCmdParam = ENCOUNTER_ID(encTable->standard[5]);
    for (i = 0; i < 5; i++) {
        prob += ENCOUNTER_PROB(encTable->standard[i]);
        if (rand < prob) {
            g_FieldState.eventCmdParam = ENCOUNTER_ID(encTable->standard[i]);
            break;
        }
    }

    // Try again with new random number if we get the same encounter twice in a row.
    if (g_FieldState.eventCmdParam != g_PrevEncounterId) {
        g_PrevEncounterId = g_FieldState.eventCmdParam;
        return;
    }

    prob = 0;
    rand = FieldGetNextRandomU8() >> 2;
    g_FieldState.eventCmdParam = ENCOUNTER_ID(encTable->standard[5]);
    for (i = 0; i < 5; i++) {
        prob += ENCOUNTER_PROB(encTable->standard[i]);
        if (rand < prob) {
            g_FieldState.eventCmdParam = ENCOUNTER_ID(encTable->standard[i]);
            // Bug: If we get encounter 6, this doesn't get updated.
            g_PrevEncounterId = g_FieldState.eventCmdParam;
            return;
        }
    }
}
