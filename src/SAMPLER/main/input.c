//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "main/main_private.h"
#include <libetc.h>

// Counter values. The counter goes back to 0 at each, so a held key repeats every 4th frame,
// for the first time 15 frames after the press (14 in battle)
#define REPEAT_DELAY 10
#define REPEAT_RATE 3

typedef struct {
    s16 enabled[2];
    s16 counter[2];
} PadRepeatState;

static PadRepeatState s_PadRepeatState = {{0}, {0}};
static PadRepeatState s_PadBattleRepeatState = {{0}, {0}};
s32 g_InputFlag = 0; // not used

// The pads as the battle sees them, once per battle frame
void InputUpdateBattleKeyStates(void) {
    u16 keys;
    u16 keys1;
    u16 changed;

    keys1 = g_Pad1Keys;
    keys = g_Pad0Keys;
    g_Pad0BattleKeys.keys = keys;
    g_Pad1BattleKeys.keys = keys1;
    changed = keys ^ g_Pad0BattleKeys.prev;
    g_Pad0BattleKeys.pressed = changed & keys;
    if (g_Pad0BattleKeys.keys != g_Pad0BattleKeys.prev) {
        s_PadBattleRepeatState.enabled[0] = 0;
        s_PadBattleRepeatState.counter[0] = 0;
    }
    if (s_PadBattleRepeatState.enabled[0]) {
        if (s_PadBattleRepeatState.counter[0] == REPEAT_RATE) {
            g_Pad0BattleKeys.repeat = keys;
            s_PadBattleRepeatState.counter[0] = 0;
        } else {
            s_PadBattleRepeatState.counter[0]++;
            g_Pad0BattleKeys.repeat = 0;
        }
    } else {
        if (s_PadBattleRepeatState.counter[0] == REPEAT_DELAY) {
            s_PadBattleRepeatState.enabled[0] = 1;
            s_PadBattleRepeatState.counter[0] = 0;
        } else {
            s_PadBattleRepeatState.counter[0]++;
        }
        g_Pad0BattleKeys.repeat = 0;
    }
    keys = g_Pad1BattleKeys.keys;
    changed = keys ^ g_Pad1BattleKeys.prev;
    g_Pad1BattleKeys.pressed = changed & keys;
    if (g_Pad1BattleKeys.keys != g_Pad1BattleKeys.prev) {
        s_PadBattleRepeatState.enabled[1] = 0;
        s_PadBattleRepeatState.counter[1] = 0;
    }
    if (s_PadBattleRepeatState.enabled[1]) {
        if (s_PadBattleRepeatState.counter[1] == REPEAT_RATE) {
            g_Pad1BattleKeys.repeat = keys;
            s_PadBattleRepeatState.counter[1] = 0;
        } else {
            s_PadBattleRepeatState.counter[1]++;
            g_Pad1BattleKeys.repeat = 0;
        }
    } else {
        if (s_PadBattleRepeatState.counter[1] == REPEAT_DELAY) {
            s_PadBattleRepeatState.enabled[1] = 1;
            s_PadBattleRepeatState.counter[1] = 0;
        } else {
            s_PadBattleRepeatState.counter[1]++;
        }
        g_Pad1BattleKeys.repeat = 0;
    }
    g_Pad0BattleKeys.prev = g_Pad0BattleKeys.keys;
    g_Pad1BattleKeys.prev = g_Pad1BattleKeys.keys;
}

// Reads the pads
void InputUpdateKeyStates(void) {
    s32 keys = PadRead(1);
    u16 keys1;
    u16 changed;

    g_Pad1Keys = keys >> 16;
    g_Pad0Keys = keys;
    g_Pad0KeysPressed = (keys ^ g_Pad0KeysPrev) & keys;
    g_Pad0KeysRepeat = 0;
    if (g_Pad0Keys != g_Pad0KeysPrev) {
        s_PadRepeatState.counter[0] = 0;
        s_PadRepeatState.enabled[0] = 0;
    } else if (s_PadRepeatState.enabled[0]) {
        if (s_PadRepeatState.counter[0] == REPEAT_RATE) {
            g_Pad0KeysRepeat = keys;
            s_PadRepeatState.counter[0] = 0;
        } else {
            s_PadRepeatState.counter[0]++;
        }
    } else {
        if (s_PadRepeatState.counter[0] == REPEAT_DELAY) {
            s_PadRepeatState.enabled[0] = 1;
            s_PadRepeatState.counter[0] = 0;
        } else {
            s_PadRepeatState.counter[0]++;
        }
    }

    keys1 = g_Pad1Keys;
    changed = keys1 ^ g_Pad1KeysPrev;
    g_Pad1KeysPressed = changed & keys1;
    if (g_Pad1Keys != g_Pad1KeysPrev) {
        s_PadRepeatState.enabled[1] = 0;
        s_PadRepeatState.counter[1] = 0;
    } else if (s_PadRepeatState.enabled[1]) {
        if (s_PadRepeatState.counter[1] == REPEAT_RATE) {
            g_Pad1KeysRepeat = keys1;
            s_PadRepeatState.counter[1] = 0;
        } else {
            s_PadRepeatState.counter[1]++;
            g_Pad1KeysRepeat = 0;
        }
    } else {
        if (s_PadRepeatState.counter[1] == REPEAT_DELAY) {
            s_PadRepeatState.enabled[1] = 1;
            s_PadRepeatState.counter[1] = 0;
        } else {
            s_PadRepeatState.counter[1]++;
        }
        g_Pad1KeysRepeat = 0;
    }
    g_Pad0KeysPrev = g_Pad0Keys;
    g_Pad1KeysPrev = g_Pad1Keys;
}
