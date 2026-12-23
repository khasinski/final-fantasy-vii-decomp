//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ s16 cmd;
    /* 0x02 */ u16 pad02;
    /* 0x04 */ s32 param1;
    /* 0x08 */ s32 param2;
} CondorSoundCmd;

extern u32 g_CondorPadTrig;
extern s16 g_CondorConfirmY;
extern CondorSoundCmd g_CondorSoundCmd;
extern s32 g_CondorResult;
extern s16 g_CondorFlag3;
extern s16 g_CondorFlag4;
extern s16 g_CondorFlag5;
extern s32 g_CondorSubMode;
extern s16 g_CondorFlagD;
extern s16 g_CondorUploadIconId;
extern s16 g_CondorScrollY;
extern s16 g_CondorCursorSprY;

void CondorSubmitSound(void);

void CondorUpdateConfirmMenu(void) {
    if (g_CondorPadTrig & 0x20) {
        if (g_CondorConfirmY == 0) {
            g_CondorSoundCmd.cmd = 0x2B;
            g_CondorSoundCmd.param1 = 0x40;
            g_CondorSoundCmd.param2 = 1;
            CondorSubmitSound();
            g_CondorResult = 3;
        } else {
            g_CondorSoundCmd.cmd = 0x2B;
            g_CondorSoundCmd.param1 = 0x40;
            g_CondorSoundCmd.param2 = 4;
            CondorSubmitSound();
            g_CondorFlag3 = 1;
            g_CondorFlag4 = 1;
            g_CondorFlag5 = 1;
            g_CondorSubMode = 0;
            g_CondorFlagD = 0;
            g_CondorUploadIconId = 12;
        }
    }

    if (g_CondorPadTrig & 0x40) {
        g_CondorSoundCmd.cmd = 0x2B;
        g_CondorSoundCmd.param1 = 0x40;
        g_CondorSoundCmd.param2 = 4;
        CondorSubmitSound();
        g_CondorFlag3 = 1;
        g_CondorFlag4 = 1;
        g_CondorFlag5 = 1;
        g_CondorSubMode = 0;
        g_CondorFlagD = 0;
        g_CondorUploadIconId = 12;
    }

    if (g_CondorPadTrig & 0x1000) {
        g_CondorSoundCmd.cmd = 0x2B;
        g_CondorSoundCmd.param1 = 0x40;
        g_CondorSoundCmd.param2 = 1;
        CondorSubmitSound();
        g_CondorConfirmY -= 16;
        if (g_CondorConfirmY < 0) {
            g_CondorConfirmY = 16;
        }
    }

    if (g_CondorPadTrig & 0x4000) {
        g_CondorSoundCmd.cmd = 0x2B;
        g_CondorSoundCmd.param1 = 0x40;
        g_CondorSoundCmd.param2 = 1;
        CondorSubmitSound();
        g_CondorConfirmY += 16;
        if (g_CondorConfirmY > 16) {
            g_CondorConfirmY = 0;
        }
    }

    g_CondorCursorSprY = g_CondorScrollY + (s16)(g_CondorConfirmY + 76);
}
