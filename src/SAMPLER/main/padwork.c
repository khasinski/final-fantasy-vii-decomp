//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "main/main_private.h"

// The battle menu keeps these from one battle to the next.
s32 g_BattleCursorMemory = 1;
u16 g_BattleTargetCountReturnWidget = 0xFFFF;
s16 g_BattleTargetCountReturnList = -1;
s16 g_BattleTargetReturnWidget = -1;
s16 g_BattleTargetReturnList = -1;
DVECTOR g_BattleHandCursorPos = {0, 0};
s16 g_BattleHelpEnabled = 0;
s16 g_BattleMenuCommandId = 0;
s16 g_BattleMenuActionId = 0;
s16 g_BattleMenuPartySlot = 0;
s16 g_BattleMenuLimitSlot = 0;
u16 g_BattleMenuTargetFlags = 0;

// Pad state shared by the whole game, updated in input.c. The battle keys do not change while the
// battle is waiting for a frame.
volatile u16 g_Pad0Keys = 0;
u16 g_Pad0KeysPrev = 0;
u16 g_Pad0KeysPressed = 0;
u16 g_Pad0KeysRepeat = 0;
volatile u16 g_Pad1Keys = 0;
u16 g_Pad1KeysPrev = 0;
u16 g_Pad1KeysPressed = 0;
u16 g_Pad1KeysRepeat = 0;
BattlePad g_Pad0BattleKeys = {0, 0, 0, 0};
BattlePad g_Pad1BattleKeys = {0, 0, 0, 0};
