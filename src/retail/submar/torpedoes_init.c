//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include <common.h>
#include <libgte.h>

#define setVec(v, x, y, z) ((v)->vx = (x), (v)->vy = (y), (v)->vz = (z))

typedef struct {
    /* 0x00 */ VECTOR pos;
    /* 0x10 */ VECTOR vel;
    /* 0x20 */ SVECTOR rot;
    /* 0x28 */ u8 pad28[0x10];
    /* 0x38 */ SVECTOR dir;
    /* 0x40 */ SVECTOR rot2;
    /* 0x48 */ SVECTOR dir2;
    /* 0x50 */ u8 pad50[0x14];
    /* 0x64 */ s32 unk64;
    /* 0x68 */ s32 unk68;
    /* 0x6C */ void* model;
    /* 0x70 */ s32 unk70;
    /* 0x74 */ s32 unk74;
    /* 0x78 */ s32 unk78;
    /* 0x7C */ s32 unk7C;
    /* 0x80 */ s32 unk80;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ u8 pad88[0x40];
} SubTorpedo;

extern SubTorpedo g_SubTorpedoes[32];
extern void* g_SubTorpedoModelA;
extern void* g_SubTorpedoModelB;
extern s32 g_SubTorpedoCount;

void SubInitTorpedoes(void) {
    u32 i;

    for (i = 0; i < 32; i++) {
        setVec(&g_SubTorpedoes[i].pos, 0, 0, 0);
        setVec(&g_SubTorpedoes[i].vel, 0, 0, 0);
        setVec(&g_SubTorpedoes[i].rot, 0, 0, 0);
        setVec(&g_SubTorpedoes[i].dir, 0, 0, 0x1000);
        setVec(&g_SubTorpedoes[i].rot2, 0, 0, 0);
        setVec(&g_SubTorpedoes[i].dir2, 0, 0, 0x1000);
        g_SubTorpedoes[i].unk64 = 0;
        g_SubTorpedoes[i].unk68 = 0x1000;
        g_SubTorpedoes[i].unk70 = 0;
        g_SubTorpedoes[i].unk74 = 0;
        g_SubTorpedoes[i].unk78 = 0x20;
        g_SubTorpedoes[i].unk7C = 1;
        g_SubTorpedoes[i].unk80 = 0;
        g_SubTorpedoes[i].unk84 = 0;
    }
    for (i = 0; i < 16; i++) {
        g_SubTorpedoes[i].model = g_SubTorpedoModelA;
    }
    for (i = 16; i < 32; i++) {
        g_SubTorpedoes[i].model = g_SubTorpedoModelB;
    }
    g_SubTorpedoCount = 0;
}
