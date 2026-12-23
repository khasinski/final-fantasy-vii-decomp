//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Loads the two files of sounds, sets the volumes and starts the sounds that go on all the time.
void SubLoadMusic(u8 mission) {
    SystemLoadFileBySector(g_SubMusicFiles[0].lba, g_SubMusicFiles[0].size, g_SubStoryMusic, 0);
    while (SystemCdromReadChain() != 0) {
    }

    SystemLoadFileBySector(g_SubMusicFiles[1].lba, g_SubMusicFiles[1].size, g_SubAlertMusic, 0);
    while (SystemCdromReadChain() != 0) {
    }

    g_AkaoCmd.opcode = 0xC0;
    g_AkaoCmd.params[0] = 1;
    AkaoExec();

    g_AkaoCmd.opcode = 0xA0;
    g_AkaoCmd.params[0] = 0x7E;
    AkaoExec();

    g_AkaoCmd.opcode = 0xA1;
    g_AkaoCmd.params[0] = 1;
    AkaoExec();

    g_AkaoCmd.opcode = 0xA2;
    g_AkaoCmd.params[0] = 1;
    AkaoExec();

    g_AkaoCmd.opcode = 0xA3;
    g_AkaoCmd.params[0] = 0x7E;
    AkaoExec();

    g_AkaoCmd.opcode = 0x29;
    g_AkaoCmd.params[0] = 0x40;
    g_AkaoCmd.params[1] = 0x238;
    AkaoExec();

    g_AkaoCmd.opcode = 0x2A;
    g_AkaoCmd.params[0] = 0x40;
    g_AkaoCmd.params[1] = 0x230;
    AkaoExec();
}
