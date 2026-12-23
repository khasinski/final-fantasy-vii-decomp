//! PSYQ=3.5

#include <common.h>

typedef struct {
    /* 0x00 */ s16 cmd;
    /* 0x02 */ u16 pad02;
    /* 0x04 */ s32 param1;
    /* 0x08 */ s32 param2;
} SnoboSoundPacket;

extern SnoboSoundPacket g_SnoboSoundCmd;

void SnoboSubmitSound(void);

void SnoboPlayChannelSfx(s32 ch, s32 sfxId, s32 vol) {
    if (vol != 0) {
        g_SnoboSoundCmd.cmd = ch + 159;
        g_SnoboSoundCmd.param1 = vol;
        SnoboSubmitSound();
    }
    g_SnoboSoundCmd.cmd = ch + 39;
    g_SnoboSoundCmd.param1 = 0x40;
    g_SnoboSoundCmd.param2 = sfxId;
    SnoboSubmitSound();
}
