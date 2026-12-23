//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct {
    u8 pad00[0xC];
    u8* secFlags;
} SnowCourseHdr;

extern SnowCourseHdr* g_SnowCourseHdr;
extern s16 g_SnowCurTile;
extern u8 g_SnowReverbFlag;
extern s32 g_SoundCmdArg1;
extern s32 g_SoundCmdArg2;
extern s16 g_SoundCmdId;

extern void SoundExecCmd(void);

void SnowUpdateReverbMode(void) {
    u8 flag = g_SnowCourseHdr->secFlags[g_SnowCurTile] & 4;

    if (flag != g_SnowReverbFlag) {
        g_SnowReverbFlag = flag;
        if (flag != 0) {
            g_SoundCmdArg1 = 0x1E;
            g_SoundCmdArg2 = 1;
        } else {
            g_SoundCmdArg1 = 8;
            g_SoundCmdArg2 = 0x7F;
        }
        g_SoundCmdId = 0xC1;
        SoundExecCmd();
    }
}
