//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ s16 cmd;
    /* 0x02 */ u16 pad02;
    /* 0x04 */ s32 param1;
    /* 0x08 */ s32 param2;
} SubmarSoundCmd;

typedef struct {
    /* 0x00 */ s32 lba;
    /* 0x04 */ s32 size;
} SubmarFileSpec;

extern SubmarFileSpec g_SubmarSndFiles[2];
extern u8 g_SubmarSndBuf0[];
extern u8 g_SubmarSndBuf1[];
extern SubmarSoundCmd g_SubmarSoundCmd;

void SubmarCdRead(s32 lba, s32 size, void* dst, s32 mode);
s32 SystemCdromReadChain(void);
void SubmarSubmitSound(void);

void SubmarLoadSoundBank(void) {
    SubmarCdRead(g_SubmarSndFiles[0].lba, g_SubmarSndFiles[0].size, g_SubmarSndBuf0, 0);
    while (SystemCdromReadChain() != 0) {
    }

    SubmarCdRead(g_SubmarSndFiles[1].lba, g_SubmarSndFiles[1].size, g_SubmarSndBuf1, 0);
    while (SystemCdromReadChain() != 0) {
    }

    g_SubmarSoundCmd.cmd = 0xC0;
    g_SubmarSoundCmd.param1 = 1;
    SubmarSubmitSound();

    g_SubmarSoundCmd.cmd = 0xA0;
    g_SubmarSoundCmd.param1 = 0x7E;
    SubmarSubmitSound();

    g_SubmarSoundCmd.cmd = 0xA1;
    g_SubmarSoundCmd.param1 = 1;
    SubmarSubmitSound();

    g_SubmarSoundCmd.cmd = 0xA2;
    g_SubmarSoundCmd.param1 = 1;
    SubmarSubmitSound();

    g_SubmarSoundCmd.cmd = 0xA3;
    g_SubmarSoundCmd.param1 = 0x7E;
    SubmarSubmitSound();

    g_SubmarSoundCmd.cmd = 0x29;
    g_SubmarSoundCmd.param1 = 0x40;
    g_SubmarSoundCmd.param2 = 0x238;
    SubmarSubmitSound();

    g_SubmarSoundCmd.cmd = 0x2A;
    g_SubmarSoundCmd.param1 = 0x40;
    g_SubmarSoundCmd.param2 = 0x230;
    SubmarSubmitSound();
}
