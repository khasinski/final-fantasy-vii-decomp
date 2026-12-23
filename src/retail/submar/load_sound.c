//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Loads the two pieces of music, sets the volumes and starts the two sounds that go on all the time.
void SubLoadMusic(u8 mission) {
    SystemLoadFileBySector(g_SubMusicFiles[0].lba, g_SubMusicFiles[0].size, g_SubStoryMusic, 0);
    while (SystemCdromReadChain() != 0) {
    }

    SystemLoadFileBySector(g_SubMusicFiles[1].lba, g_SubMusicFiles[1].size, g_SubAlertMusic, 0);
    while (SystemCdromReadChain() != 0) {
    }

    g_AkaoCmd.opcode = AKAO_VOLUME_SET;
    g_AkaoCmd.params[0] = 1;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT2;
    g_AkaoCmd.params[0] = 0x7E;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT1;
    g_AkaoCmd.params[0] = 1;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT0;
    g_AkaoCmd.params[0] = 1;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT3;
    g_AkaoCmd.params[0] = 0x7E;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_PLAY_SLOT1;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    g_AkaoCmd.params[1] = SUB_SOUND_ENGINES;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_PLAY_SLOT0;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    g_AkaoCmd.params[1] = SUB_SOUND_TORPEDOES;
    AkaoExec();
}
