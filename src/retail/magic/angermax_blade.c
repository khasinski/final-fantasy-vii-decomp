//! PSYQ=3.3 CC1=2.6.3
#include "angermax.h"
#include "weapon_model.h"
#include "effect_prims.h"

// Scratchpad work area
typedef struct {
    SVECTOR pos;
    MATRIX matrix;
} MagicFloorWork;

extern SVECTOR g_MagicFloorCorner0;
extern SVECTOR g_MagicFloorCorner1;
extern SVECTOR g_MagicFloorCorner2;
extern SVECTOR g_MagicFloorCorner3;
extern MATRIX g_MagicFloorMatrix;
extern SVECTOR g_MagicFloorRotation;
extern SVECTOR g_MagicTipOffset;
extern MagicFloorWork* g_MagicFloorWork;
extern MATRIX g_MagicBladeMatrix;
extern MATRIX g_MagicBladeEndMatrix;
extern ModelRenderDesc g_MagicBlade;
extern ModelRenderDesc g_MagicBladeEnd;
extern MATRIX* g_MagicBladeWork;

// Nothing starts this. The light on the ground under the tip of the weapon, flickering;
// startFrame tells whether it is dim.
void MagicDrawGroundLight(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;
    MATRIX view;
    s32 p;
    s32 flag;
    POLY_FT4* prim;
    s32 otz;

    BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleWeaponModels[g_MagicCaster].bones[0].m,
                                &g_MagicFloorWork->matrix);
    ApplyMatrixSV(&g_MagicFloorWork->matrix, &g_MagicTipOffset, &g_MagicFloorWork->pos);
    g_MagicFloorRotation.vy = rand() & 0x3FF;
    RotMatrixYXZ(&g_MagicFloorRotation, &g_MagicFloorMatrix);
    g_MagicFloorMatrix.t[0] = g_MagicFloorWork->pos.vx + g_MagicFloorWork->matrix.t[0];
    g_MagicFloorMatrix.t[2] = g_MagicFloorWork->pos.vz + g_MagicFloorWork->matrix.t[2];
    CompMatrix(&g_BattleWorldView.m, &g_MagicFloorMatrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    prim = g_BattlePrim;
    otz = RotAverage4(&g_MagicFloorCorner0, &g_MagicFloorCorner1, &g_MagicFloorCorner2,
        &g_MagicFloorCorner3, (s32*)&prim->x0, (s32*)&prim->x1, (s32*)&prim->x2, (s32*)&prim->x3, &p, &flag);
    if (otz > 0) {
        prim->tag = PRIM_LENGTH(9);
        if (effect->startFrame == 0) {
            *(u32*)&prim->r0 = FT4_GREY_TRANS;
        } else {
            *(u32*)&prim->r0 = FT4_CODE_TRANS | 0x202020;
        }
        prim->clut = 0x78C7;
        prim->tpage = 0x3A;
        *(s16*)&prim->u0 = 0xC000; // (0, 192)
        *(s16*)&prim->u1 = 0xC03F;
        *(s16*)&prim->u2 = 0xFF00;
        *(s16*)&prim->u3 = 0xFF3F;
        AddPrim(&g_cDb->ot[otz >> 2], prim);
        g_BattlePrim = prim + 1;
    }
    effect->startFrame = EFFECT_DONE;
}

// The glow of the weapon and of its tip, for the frame of a hit.
void MagicDrawBlade(void) {
    MagicSlashEffect* effect = CURRENT_EFFECT;

    CompMatrix(&g_BattleWeaponModels[g_MagicCaster].bones[0].m, &g_MagicBladeMatrix, g_MagicBladeWork);
    SetRotMatrix(g_MagicBladeWork);
    SetTransMatrix(g_MagicBladeWork);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBlade, g_cDb->ot, 12, g_MagicPrimBuffer);
    CompMatrix(&g_BattleWeaponModels[g_MagicCaster].bones[0].m, &g_MagicBladeEndMatrix, g_MagicBladeWork);
    SetRotMatrix(g_MagicBladeWork);
    SetTransMatrix(g_MagicBladeWork);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBladeEnd, g_cDb->ot, 12, g_MagicPrimBuffer);
    effect->startFrame = EFFECT_DONE;
}
