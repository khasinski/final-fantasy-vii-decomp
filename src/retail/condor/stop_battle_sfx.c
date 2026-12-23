//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ s16 cmd;
    /* 0x02 */ u16 pad02;
    /* 0x04 */ s32 param1;
    /* 0x08 */ s32 param2;
} CondorSoundCmd;

typedef struct {
    /* 0x0000 */ u8 pad0000[0x0004];
    /* 0x0004 */ u8 bgTint;
    /* 0x0005 */ u8 pad0005[0x69B7];
} CondorDoubleBuf;

extern CondorSoundCmd g_CondorSoundCmd;
extern s16 g_CondorSelectedUnit;
extern s16 g_CondorFlagD;
extern s16 g_CondorIntroStep;
extern s16 g_CondorBannerY;
extern s32 g_CondorCurBufIdx;
extern CondorDoubleBuf g_CondorBuffers[2];
extern s16 g_CondorFlag2;
extern s16 g_CondorFlag3;
extern s16 g_CondorFlag4;
extern s16 g_CondorFlag5;

void CondorSubmitSound(void);

void CondorStopBattleSfx(void) {
    g_CondorSoundCmd.cmd = 0x28;
    g_CondorSoundCmd.param1 = 0x40;
    g_CondorSoundCmd.param2 = 0;
    CondorSubmitSound();

    g_CondorSoundCmd.cmd = 0x29;
    g_CondorSoundCmd.param1 = 0x40;
    g_CondorSoundCmd.param2 = 0;
    CondorSubmitSound();

    g_CondorSoundCmd.cmd = 0x2A;
    g_CondorSoundCmd.param1 = 0x40;
    g_CondorSoundCmd.param2 = 0;
    CondorSubmitSound();

    g_CondorSoundCmd.cmd = 0x2B;
    g_CondorSoundCmd.param1 = 0x40;
    g_CondorSoundCmd.param2 = 0;
    CondorSubmitSound();

    g_CondorSelectedUnit = -1;
    g_CondorFlagD = 1;
    g_CondorIntroStep = 0;
    g_CondorBannerY = -32;

    if (g_CondorBuffers[g_CondorCurBufIdx].bgTint > 80) {
        g_CondorFlag2 = 1;
    } else {
        g_CondorFlag2 = 3;
    }

    g_CondorFlag3 = 2;
    g_CondorFlag5 = 1;
    g_CondorFlag4 = 1;
}
