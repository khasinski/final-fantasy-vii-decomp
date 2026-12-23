//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x53];
    /* 0x53 */ u8 type;
    /* 0x54 */ u8 pad54[0x24];
} CondorUnit;

extern s16 g_CondorCurUnit;
extern CondorUnit g_CondorUnits[];
extern u8 g_CondorCmdCount;
extern u8 g_CondorCmd0;
extern u8 g_CondorCmd1;

void CondorSetupUnitCommands(void) {
    switch (g_CondorUnits[g_CondorCurUnit].type) {
    case 0:
        g_CondorCmdCount = 1;
        g_CondorCmd0 = 2;
        break;
    case 3:
    case 4:
        g_CondorCmdCount = 2;
        g_CondorCmd0 = 5;
        g_CondorCmd1 = 2;
        break;
    case 1:
    case 2:
    case 5:
        g_CondorCmdCount = 1;
        g_CondorCmd0 = 3;
        break;
    case 6:
        g_CondorCmdCount = 2;
        g_CondorCmd0 = 3;
        g_CondorCmd1 = 0;
        break;
    case 7:
    default:
        g_CondorCmdCount = 0;
        break;
    }
}
