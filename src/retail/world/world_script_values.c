//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define VALUE_LITERAL 0x110

enum {
    SCRIPT_NEGATE = 0x15,
    SCRIPT_NOT = 0x17,
    SCRIPT_DISTANCE_TO_LIGHT = 0x18,
    SCRIPT_DISTANCE_TO_MODEL = 0x19,
    SCRIPT_DISTANCE_TO_POINT = 0x1A,
    SCRIPT_DIRECTION_TO_LIGHT = 0x1B, // not in the original release
    SCRIPT_MULTIPLY = 0x30,
    SCRIPT_ADD = 0x40,
    SCRIPT_SUBTRACT = 0x41,
    SCRIPT_SHIFT_LEFT = 0x50,
    SCRIPT_SHIFT_RIGHT = 0x51,
    SCRIPT_LESS = 0x60,
    SCRIPT_GREATER = 0x61,
    SCRIPT_LESS_OR_EQUAL = 0x62,
    SCRIPT_GREATER_OR_EQUAL = 0x63,
    SCRIPT_EQUAL = 0x70,
    SCRIPT_NOT_EQUAL = 0x71,
    SCRIPT_BIT_AND = 0x80,
    SCRIPT_BIT_OR = 0xA0,
    SCRIPT_AND = 0xB0,
    SCRIPT_OR = 0xC0,
    SCRIPT_STORE = 0xE0
};

typedef struct {
    s32 value;
    s16 kind; // the opcode which pushed it: a literal or one of the memory banks
} WorldScriptValue;

extern WorldScriptValue* g_WorldScriptStack;

void WmScriptWriteBank(s32 value);
s32 WmGetDistanceToActivePoint(VECTOR* position);

// Operators of the scripts. The result replaces the operands on the stack.
void WmScriptOpcode000Handle(u16 opcode) {
    VECTOR position;
    WorldActor* actor;
    s32 right;
    s32 left;

    switch (opcode) {
    case SCRIPT_NEGATE:
        g_WorldScriptStack->value = -WmScriptPopStack();
        break;
    case SCRIPT_NOT:
        g_WorldScriptStack->value = WmScriptPopStack() == 0;
        break;
    case SCRIPT_MULTIPLY:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = WmScriptPopStack() * right;
        break;
    case SCRIPT_ADD:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = WmScriptPopStack() + right;
        break;
    case SCRIPT_SUBTRACT:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = WmScriptPopStack() - right;
        break;
    case SCRIPT_LESS:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = WmScriptPopStack() < right;
        break;
    case SCRIPT_GREATER:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = right < WmScriptPopStack();
        break;
    case SCRIPT_LESS_OR_EQUAL:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = right >= WmScriptPopStack();
        break;
    case SCRIPT_GREATER_OR_EQUAL:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = WmScriptPopStack() >= right;
        break;
    case SCRIPT_EQUAL:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = WmScriptPopStack() == right;
        break;
    case SCRIPT_NOT_EQUAL:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = WmScriptPopStack() != right;
        break;
    case SCRIPT_SHIFT_LEFT:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = WmScriptPopStack() << right;
        break;
    case SCRIPT_SHIFT_RIGHT:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = WmScriptPopStack() >> right;
        break;
    case SCRIPT_BIT_AND:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = WmScriptPopStack() & right;
        break;
    case SCRIPT_BIT_OR:
        right = WmScriptPopStack();
        g_WorldScriptStack->value = WmScriptPopStack() | right;
        break;
    case SCRIPT_AND:
        right = WmScriptPopStack();
        left = WmScriptPopStack();
        g_WorldScriptStack->value = left && right;
        break;
    case SCRIPT_OR:
        right = WmScriptPopStack();
        left = WmScriptPopStack();
        g_WorldScriptStack->value = left || right;
        break;
    case SCRIPT_STORE:
        WmScriptWriteBank(WmScriptPopStack());
        break;
    case SCRIPT_DISTANCE_TO_LIGHT:
        WorldLightSelect(WmScriptPopStack(), -1);
        WmGetPosFromActiveEntity(&position);
        g_WorldScriptStack->value = WmGetDistanceToActivePoint(&position) >> 5;
        break;
    case SCRIPT_DISTANCE_TO_MODEL:
        actor = g_WorldActiveActor;
        g_WorldScriptStack->value = 0;
        if (WmSetActiveEntityWithModelId(WmScriptPopStack())) {
            g_WorldScriptStack->value = WmGetDistanceBetweenPoints(&g_WorldActiveActor->pos, &actor->pos) >> 4;
        }
        g_WorldActiveActor = actor;
        break;
    case SCRIPT_DISTANCE_TO_POINT: {
        s32 index = WmScriptPopStack();
        WorldScriptValue* result = g_WorldScriptStack;

        position = g_WorldActiveActor->pos;
        position.vy = 0;
        if (index >= 0 && index < NUM_WORLD_POINTS) {
            result->value = WmGetDistanceBetweenPoints(&position, &g_WorldScriptPoints[index]) >> 4;
        } else {
            result->value = 0;
        }
        break;
    }
#ifndef RETAIL_JP
    case SCRIPT_DIRECTION_TO_LIGHT:
        WorldLightSelect(WmScriptPopStack(), -1);
        WmGetPosFromActiveEntity(&position);
        g_WorldScriptStack->value = WorldGetDirectionToLight(&position) >> 4;
        break;
#endif
    }
    g_WorldScriptStack->kind = VALUE_LITERAL;
    g_WorldScriptStack++;
}
