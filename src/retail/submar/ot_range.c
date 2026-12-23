//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"

// Looks for the used part of the ordering table, so that the empty ends need not be drawn.
void SubTrimOt(void) {
    s16 i;
    s16 far;
    s16 near;
    u_long* entry;
    u_long* last;

    far = 0;
    i = SUB_OT_LENGTH - 1;
    entry = &g_SubOt[g_SubBuffer][SUB_OT_LENGTH - 1];
    last = &g_SubOt[g_SubBuffer][0];
    while (entry > last) {
        if (*entry != SUB_ADDR(entry) - 4) {
            far = i;
            break;
        }
        entry--;
        i--;
    }

    near = 0;
    entry = &g_SubOt[g_SubBuffer][1];
    if (*entry == SUB_ADDR(last)) {
        i = 2;
        last = &g_SubOt[g_SubBuffer][SUB_OT_LENGTH - 1];
        entry++;
        while (entry < last) {
            if (*entry != SUB_ADDR(entry) - 4) {
                near = i;
                entry[-1] = SUB_ADDR(&g_SubOt[g_SubBuffer][0]);
                break;
            }
            entry++;
            i++;
        }
    }
    g_SubOtNear = near;
    g_SubOtFar = far;
}
