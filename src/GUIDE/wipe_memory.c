//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "wipe.h"

extern void* g_Wipe3D;

void GuideFreeWipes(void) {
    if (g_WipeState == 0) {
        if (g_Wipe2D) {
            free(g_Wipe2D);
            g_Wipe2D = NULL;
        }
        if (g_Wipe3D) {
            free(g_Wipe3D);
            g_Wipe3D = NULL;
        }
        g_WipeState = WIPE_NONE;
        printf("WipeBuff Free\n");
    }
}
