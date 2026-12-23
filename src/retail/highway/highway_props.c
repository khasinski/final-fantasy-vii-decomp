//! PSYQ=3.3 COMM=true

#include "highway_private.h"

u8 g_HighwayPropPatternCount;
u8* g_HighwayPropData;
s16 g_HighwayPropRepeat[10];
u8* g_HighwayPropPatterns[256];
HighwayPropScript* g_HighwayPropCurrent;
u16 g_HighwayPropYaw[10];
u8 g_HighwayPropPatternLen[10];
u8 g_HighwayPropNeedNext[10];
HighwayPropScript* g_HighwayPropScripts[10];
s16 g_HighwayPropRecord[10];
u16 g_HighwayPropOffset[10];
u16 g_HighwayPropFlags[10];
u8 g_HighwayPropPatternPos[10];
u16 g_HighwayPropPattern[10];
u16 g_HighwayPropHeight[10];

#define USE_COURSE_PROPS(course)                                                                                       \
    {                                                                                                                  \
        g_HighwayPropData = g_HighwayCourses[course].propData;                                                         \
        g_HighwayPropScripts[0] = g_HighwayCourses[course].propScripts[0];                                             \
        g_HighwayPropScripts[1] = g_HighwayCourses[course].propScripts[1];                                             \
        g_HighwayPropScripts[2] = g_HighwayCourses[course].propScripts[2];                                             \
        g_HighwayPropScripts[3] = g_HighwayCourses[course].propScripts[3];                                             \
        g_HighwayPropScripts[4] = g_HighwayCourses[course].propScripts[4];                                             \
        g_HighwayPropScripts[5] = g_HighwayCourses[course].propScripts[5];                                             \
        g_HighwayPropScripts[6] = g_HighwayCourses[course].propScripts[6];                                             \
        g_HighwayPropScripts[7] = g_HighwayCourses[course].propScripts[7];                                             \
        g_HighwayPropScripts[8] = g_HighwayCourses[course].propScripts[8];                                             \
        g_HighwayPropScripts[9] = g_HighwayCourses[course].propScripts[9];                                             \
    }

void HighwayPropsInit(void) {
    s32 offset;
    s32 i;

    if (!g_HighwayArcadeMode) {
        USE_COURSE_PROPS(0);
    } else {
        USE_COURSE_PROPS(1);
    }
    g_HighwayPropPatternCount = *g_HighwayPropData;
    offset = g_HighwayPropPatternCount + 1;
    for (i = 0; i < g_HighwayPropPatternCount; i++) {
        if (g_HighwayArcadeMode == 0) {
            g_HighwayPropPatterns[i] =
                g_HighwayCourses[0].propData + g_HighwayPropData[offset] + (g_HighwayPropData[offset + 1] << 8);
        }
        if (g_HighwayArcadeMode == 1) {
            g_HighwayPropPatterns[i] =
                g_HighwayCourses[1].propData + g_HighwayPropData[offset] + (g_HighwayPropData[offset + 1] << 8);
        }
        offset += 2;
    }
    for (i = 0; i < LEN(g_HighwayPropRecord); i++) {
        g_HighwayPropRecord[i] = 0;
        g_HighwayPropNeedNext[i] = 1;
    }
}

void HighwayPropScriptStep(u8 index, u8* modelId, s16* offset, s16* height, u16* flags, u16* yaw) {
    u8 patternModel;
    u8 second;
    u8 third;
    HighwayPropScript* rec;

    if (g_HighwayPropNeedNext[index]) {
        rec = &g_HighwayPropScripts[index][g_HighwayPropRecord[index]];
        g_HighwayPropCurrent = rec;
        g_HighwayPropRecord[index]++;
        g_HighwayPropPattern[index] = rec->pattern;
        g_HighwayPropRepeat[index] = rec->repeat;
        g_HighwayPropOffset[index] = rec->offset;
        g_HighwayPropHeight[index] = rec->height;
        g_HighwayPropFlags[index] = rec->flags;
        g_HighwayPropYaw[index] = rec->yaw;
        g_HighwayPropPatternLen[index] = g_HighwayPropData[rec->pattern + 1];
        g_HighwayPropPatternPos[index] = 0;
        g_HighwayPropNeedNext[index] = 0;
    }
    HighwayPropPatternGet(g_HighwayPropPattern[index], g_HighwayPropPatternPos[index], &patternModel, &second,
                          &third);
    g_HighwayPropPatternPos[index]++;
    if (g_HighwayPropPatternPos[index] == g_HighwayPropPatternLen[index]) {
        g_HighwayPropPatternPos[index] = 0;
        if (!--g_HighwayPropRepeat[index]) {
            g_HighwayPropNeedNext[index] = 1;
        }
    }
    *modelId = patternModel;
    *offset = g_HighwayPropOffset[index];
    *height = g_HighwayPropHeight[index];
    *flags = g_HighwayPropFlags[index];
    *yaw = g_HighwayPropYaw[index];
}

// An entry of a pattern has three bytes. The second is read but not used, the third is not even read.
void HighwayPropPatternGet(u8 pattern, u8 index, u8* modelId, u8* second, u8* third) {
    u8* entry;

    entry = &g_HighwayPropPatterns[pattern][index * 3];
    *modelId = entry[0];
    *second = entry[1];
}
