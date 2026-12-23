//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

extern s16 g_MagicShieldFlip;
extern s16 g_MagicShieldScale;
extern s32 g_MagicShieldOffset;
extern MATRIX g_MagicShieldBase;
extern MATRIX g_MagicShieldMat;
extern s32 g_MagicShieldDesc[];

void MagicDrawShieldPrims(MATRIX* m, s32* desc);

void MagicDrawShield(void) {
    MATRIX m;

    g_MagicShieldMat.m[0][0] = g_MagicShieldMat.m[2][2] = g_MagicShieldScale;
    g_MagicShieldMat.t[2] = g_MagicShieldFlip != 0 ? g_MagicShieldOffset : -g_MagicShieldOffset;
    CompMatrix(&g_MagicShieldBase, &g_MagicShieldMat, &m);
    MagicDrawShieldPrims(&m, g_MagicShieldDesc);
}
