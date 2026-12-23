//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

void SnowRunScript(void);

// Plays the script of the rider, who stands up first.
void SnowStateScript(SnowRider* rider, s32 init) {
    if (init) {
        g_SnowRider.fall[2] = 0;
        g_SnowRider.fall[1] = 0;
        g_SnowRider.fall[0] = 0;
    }
    SnowRunScript();
}
