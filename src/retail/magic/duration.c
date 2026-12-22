//! PSYQ=3.3 CC1=2.6.3

#include "camera.h"

extern s16 g_MagicCameraVars[];

// Nonnegative operands are frame counts. Negative operands are CAM_VAR(n).
s32 MagicReadScriptValue(s16** script) {
    s16* cursor = *script;
    s32 word;

    *script = cursor + 1;
    word = *cursor;
    if (word < 0) {
        word = g_MagicCameraVars[-word - 1];
    }
    return word;
}
