//! PSYQ=3.3
#include "condor.h"
#include "line.h"

// Finds the commands for the current unit. No unit gets the commands 1 and 4, which only close the menu.
void CondorSetupCommands(void) {
    switch (g_CondorUnits[g_CondorCurUnit].aiType) {
    case 0:
        g_CondorCmdCount = 1;
        g_CondorCmd0 = CONDOR_COMMAND_REMOVE;
        break;
    case CONDOR_AI_ROLL:
    case CONDOR_AI_LOB:
        g_CondorCmdCount = 2;
        g_CondorCmd0 = CONDOR_COMMAND_TURN;
        g_CondorCmd1 = CONDOR_COMMAND_REMOVE;
        break;
    case CONDOR_AI_FIGHT:
    case CONDOR_AI_SHOOT:
    case CONDOR_AI_REPAIR:
        g_CondorCmdCount = 1;
        g_CondorCmd0 = CONDOR_COMMAND_MOVE;
        break;
    case CONDOR_AI_WORK:
        g_CondorCmdCount = 2;
        g_CondorCmd0 = CONDOR_COMMAND_MOVE;
        g_CondorCmd1 = CONDOR_COMMAND_BOMB;
        break;
    case CONDOR_AI_ENEMY:
    default:
        g_CondorCmdCount = 0;
        break;
    }
}

// The one that the menu points at.
#define CONDOR_CHOSEN_COMMAND(cmd)                                                                 \
    if (g_CondorCmdCount == 0) {                                                                   \
        g_CondorCmd0 = CONDOR_COMMAND_NONE;                                                        \
    }                                                                                              \
    cmd = g_CondorCmd0;                                                                            \
    if (g_CondorMenuCursor == 1) {                                                                 \
        cmd = g_CondorCmd1;                                                                        \
    }                                                                                              \
    if (g_CondorMenuCursor == 2) {                                                                 \
        cmd = g_CondorCmd2;                                                                        \
    }

// Does what the menu points at.
void CondorExecMenuSelection(void) {
    u8 cmd;
    CondorUnit* unit;

    CONDOR_CHOSEN_COMMAND(cmd);

    unit = &g_CondorUnits[g_CondorCurUnit];
    switch (cmd) {
    case CONDOR_COMMAND_BOMB:
        if (!(unit->pathPos & CONDOR_BOMB_IS_SET)) {
            unit->state = CONDOR_SETS_BOMB;
            g_CondorUiState = CONDOR_UI_MAP;
            unit->dir = 0;
            unit->targetY = 0;
            unit->targetX = 0;
            unit->vel.vy = 0;
            unit->vel.vx = 0;
            CondorChangeLight(CONDOR_LIGHT_FULL);
            g_CondorCurUnit = -1;
            g_CondorCursorMoved = 1;
        } else {
            CondorPlayMenuSound(CONDOR_SOUND_REFUSED);
        }
        break;

    case 1:
        CondorLeaveUnit();
        break;

    case CONDOR_COMMAND_REMOVE:
        CondorRemoveSelectedUnit();
        CondorLeaveUnit();
        break;

    case CONDOR_COMMAND_MOVE:
        g_CondorUiState = CONDOR_UI_GOAL;
        g_CondorOrderType = CONDOR_ORDER_GO;
        g_CondorGoal.x = g_CondorCursor.x;
        g_CondorGoal.y = g_CondorCursor.y;
        break;

    case 4:
        CondorLeaveUnit();
        break;

    case CONDOR_COMMAND_TURN:
        g_CondorRingFront = 0;
        g_CondorOldAim = g_CondorUnits[g_CondorCurUnit].aimDir;
        g_CondorAimAngle = (g_CondorOldAim + 512) & 0xFFF;
        g_CondorRangeRadius = unit->range;
        g_CondorSubMode = CONDOR_MODE_TURN;
        break;

    default:
        CondorLeaveUnit();
        break;
    }
}

// Gives the order after its goal was picked. Only one of the commands needs a goal.
void CondorConfirmGoal(void) {
    u8 cmd;

    CONDOR_CHOSEN_COMMAND(cmd);
    switch (cmd) {
    case CONDOR_COMMAND_BOMB:
    case 1:
    case CONDOR_COMMAND_REMOVE:
        break;
    case CONDOR_COMMAND_MOVE:
        CondorGiveOrder(g_CondorCurUnit);
        break;
    case 4:
    case CONDOR_COMMAND_TURN:
    case 6:
        break;
    }
}

// Sends a unit straight to the goal.
void CondorStartPath(CondorUnit* unit) {
    unit->vel.vx = 0;
    unit->vel.vy = 0;
    unit->vel.vz = 0;
    unit->targetX = g_CondorGoal.x;
    unit->targetY = g_CondorGoal.y;
    CondorStartLine(unit->pos.vx, unit->pos.vy, unit->targetX, unit->targetY);
    unit->vel.vx = g_CondorLineStepX;
    unit->vel.vy = g_CondorLineStepY;
    unit->dir = CondorDirToAngle(&unit->vel);
    unit->flash = 0;
}

// The unit gets the closest target, or the one that the player picks from a few. The status is 2
// when the player gave up.
static inline void CondorPickTarget(void) {
    CondorFindUnitsAt(&g_CondorGoal);
    if (g_CondorHitCount >= 2) {
        CondorChooseUnit();
    }
}

// Gives a unit the order that was picked. Nothing gives the orders 1, 5 and 6.
void CondorGiveOrder(s32 index) {
    CondorUnit* unit = &g_CondorUnits[index];

    unit->order = g_CondorOrderType;
    g_CondorOrderStatus = CONDOR_ORDER_OPEN;
    switch (g_CondorOrderType) {
    case CONDOR_ORDER_ATTACK:
    case 1:
        CondorPickTarget();
        if (g_CondorOrderStatus != CONDOR_ORDER_CANCELLED) {
            unit->state = CONDOR_CHASES;
            unit->animFlags = CONDOR_MOVES | CONDOR_FIGHTS;
            unit->target = g_CondorSelectedTarget;
            CondorStartPath(unit);
        }
        break;
    case CONDOR_ORDER_HEAL:
        CondorPickTarget();
        if (g_CondorOrderStatus != CONDOR_ORDER_CANCELLED) {
            unit->state = CONDOR_GOES_TO_HEAL;
            unit->animFlags = CONDOR_MOVES | CONDOR_HEALS;
            unit->target = g_CondorSelectedTarget;
            CondorStartPath(unit);
        }
        break;
    case CONDOR_ORDER_GO:
        unit->state = CONDOR_WALKS;
        unit->animFlags = CONDOR_MOVES;
        unit->target = g_CondorSelectedTarget;
        CondorStartPath(unit);
        unit->owner = CONDOR_NO_UNIT;
        unit->duelStep = 0;
        unit->damage = 0;
        unit->unused2F = 0;
        unit->target = CONDOR_NO_UNIT;
        unit->flags &= 0xFF & ~(CONDOR_UNIT_DUEL | CONDOR_UNIT_ASIDE | CONDOR_UNIT_OFF_GROUND);
        break;
    case CONDOR_ORDER_STAY:
        unit->state = CONDOR_STANDS;
        unit->animFlags = 0;
        unit->targetX = 0;
        unit->targetY = 0;
        unit->target = CONDOR_NO_UNIT;
        break;
    case 5:
        unit->state = 6;
        unit->animFlags = 9;
        CondorStartPath(unit);
        unit->target = CONDOR_NO_UNIT;
        break;
    case 6:
        unit->state = 7;
        unit->animFlags = 17;
        CondorStartPath(unit);
        unit->target = CONDOR_NO_UNIT;
        break;
    }
}
