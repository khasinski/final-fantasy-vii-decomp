//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

extern u8 g_Snow2SpawnGroupA[];
extern u8 g_Snow2SpawnGroupB[];
extern u8 g_Snow2SpawnGroupC[];
extern u8 g_Snow2SpawnGroupD[];
extern s16 g_Snow2FinishFlag;
extern u32 g_Snow2ElapsedTime;
extern u8 g_Snow2BranchSet;
extern s16 g_Snow2CurSection;
extern s16 g_Snow2CourseIdx;

void Snow2SpawnPropsA(s16 sec, void* data);
void Snow2SpawnPropsB(s16 sec, void* data);
void Snow2SpawnPropsC(s16 sec, void* data);

void Snow2CourseSecA(s32 sec, s32 init) {
    if (init != 0) {
        Snow2SpawnPropsA(sec, g_Snow2SpawnGroupA);
        Snow2SpawnPropsB(sec, g_Snow2SpawnGroupB);
        Snow2SpawnPropsC(sec, g_Snow2SpawnGroupC);
        if (g_Snow2FinishFlag != 0 && g_Snow2ElapsedTime != 0 && g_Snow2ElapsedTime <= 0x11FFFFF) {
            Snow2SpawnPropsB(sec, g_Snow2SpawnGroupD);
        }
    }

    if (g_Snow2BranchSet == 0 && g_Snow2CurSection == sec) {
        g_Snow2CourseIdx = 2;
        g_Snow2BranchSet = 1;
    }
}
