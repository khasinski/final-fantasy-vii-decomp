//! PSYQ=3.3
#include "combat.h"

// 3 differences, all registers. A dead store after the call of CondorDuel hides them, which says
// nothing about the original.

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
