//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ VECTOR velocity;
    /* 0x30 */ u8 pad30[0x10];
    /* 0x40 */ MATRIX turn;
} SnowSplitWork;

extern u16 g_SnoboSinCosTable[][2];

void SnowSplitTree(SnowProp* tree, u16 turn, s32 angle, SnowSplitWork* work) {
    SnowProp* half = SnowAllocProp();
    u16* entry;
    s32 sin;
    s32 cos;

    if (half) {
        *half = *tree;
        half->init.rot.pad = 0;
        half->init.rot.vy = turn + half->init.rot.vy;
        entry = g_SnoboSinCosTable[angle & 0xFFF];
        sin = entry[0];
        cos = entry[1];
        work->turn.m[0][1] = 0;
        work->turn.m[1][0] = 0;
        work->turn.m[1][1] = 0x1000;
        work->turn.m[1][2] = 0;
        work->turn.m[2][1] = 0;
        work->turn.m[0][2] = sin;
        work->turn.m[0][0] = cos;
        work->turn.m[2][2] = cos;
        work->turn.m[2][0] = -sin;
        ApplyMatrixLV(&work->turn, (VECTOR*)&tree->velX, &work->velocity);
        half->velX = work->velocity.vx;
        half->velZ = work->velocity.vz;
    }
}
