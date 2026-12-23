//! PSYQ=3.3 CC1=2.7.2 UNROLL=true

#include <game.h>
#include "chocobo_retail.h"

void ChocoboInitMusic(void) {
    g_AkaoCmd.opcode = 0x23;
    g_AkaoCmd.params[0] = 0x40;
    g_AkaoCmd.params[4] = 0;
    g_AkaoCmd.params[3] = 0;
    g_AkaoCmd.params[2] = 0;
    g_AkaoCmd.params[1] = 0;
    AkaoExec();
    g_AkaoCmd.opcode = 0xA0;
    g_AkaoCmd.params[0] = 0x7F;
    AkaoExec();
    g_AkaoCmd.opcode = 0xA1;
    g_AkaoCmd.params[0] = 0x7F;
    AkaoExec();
    g_AkaoCmd.opcode = 0xA2;
    g_AkaoCmd.params[0] = 0x7F;
    AkaoExec();
    g_AkaoCmd.opcode = 0xA3;
    g_AkaoCmd.params[0] = 0x7F;
    AkaoExec();
}
