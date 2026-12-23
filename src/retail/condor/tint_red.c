//! PSYQ=3.3

#include <common.h>
#include <libgte.h>
#include <libgpu.h>

typedef struct {
    /* 0x00 */ POLY_GT3 poly[2];
    /* 0x50 */ u8 pad50[0x18];
} CondorTerrainTri;

extern s32 g_CondorBufIdx;
extern CondorTerrainTri* g_CondorTerrainTris;
extern s16 g_CondorTerrainTriCount;

void CondorTintTerrainRed(u8* param) {
    s32 i;
    s32 count;
    CondorTerrainTri* tri;

    count = g_CondorTerrainTriCount;
    tri = g_CondorTerrainTris;
    for (i = 0; i < count; i++, tri++) {
        setRGB0(&tri->poly[g_CondorBufIdx], param[5], 0, 0);
        setRGB1(&tri->poly[g_CondorBufIdx], param[5], 0, 0);
        setRGB2(&tri->poly[g_CondorBufIdx], param[5], 0, 0);
    }
}
