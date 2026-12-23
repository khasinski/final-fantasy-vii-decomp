//! PSYQ=3.3 CC1=2.6.3
#define MAGIC_CAMERA_RECHECK_PAUSE // g_BattlePaused is volatile here too
// odin1 0x3dc0: the original loads the pause flag after storing the effect, shifts the frame before it compares it
// with 5, and takes the sign of the product first when it divides by 5. The first scheduling pass moves these three
// instructions later here. Without that pass (-fno-schedule-insns) the start is right, but other places are not.
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define WORK_MATRIX ((MATRIX*)0x1F800000)

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad4[14];
} MagicOdinEffect;

typedef struct {
    s32 size; // of the vertices, in bytes
    SVECTOR vertices[1];
} MagicVertexList;

extern MagicOdinEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView;
extern ModelRenderDesc g_MagicShell;
extern ModelRenderDesc g_MagicCore;
extern MATRIX g_MagicShellMatrix;
extern MATRIX g_MagicCoreMatrix;
extern TILE g_MagicMorphFlash[2]; // by frame
extern CVECTOR g_MagicMorphFlashColor;
extern s32 g_MagicMorphFlashIndex;
extern POLY_G4 g_MagicMorphStripes[4][16];
extern MagicVertexList g_MagicShellModel;
extern SVECTOR g_MagicShellShape[];
extern SVECTOR g_MagicShellDeltas[];
extern MagicVertexList g_MagicCoreModel;
extern SVECTOR g_MagicCoreShape[];
extern SVECTOR g_MagicCoreDeltas[];
extern s32 g_MagicMorphLevel;

void MagicMorphVertices(MagicVertexList* model, SVECTOR* to, SVECTOR* deltas, s32 progress);

// The shell and the core grow dark and turn while they take their other shape.
void MagicUpdateMorph(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 progress;
    s32 i, j;

    if (!g_BattlePaused && effect->frame == 0) {
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 16; j++) {
                g_MagicMorphStripes[i][j].tag = 8 << 24;
                *(u32*)&g_MagicMorphStripes[i][j].r0 = 0x3AFFC040;
                *(u32*)&g_MagicMorphStripes[i][j].r1 = 0;
                *(u32*)&g_MagicMorphStripes[i][j].r2 = 0x3AFFC040;
                *(u32*)&g_MagicMorphStripes[i][j].r3 = 0;
                if (j > 0) {
                    CatPrim(&g_MagicMorphStripes[i][j - 1], &g_MagicMorphStripes[i][j]);
                }
            }
        }
    }
    frame = effect->frame;
    if (frame < 20) {
        g_MagicShell.color = g_MagicCore.color = 0xC00;
        g_MagicCoreMatrix.t[0] += 5;
        goto draw;
    }
    frame -= 20;
    if (frame < 15) {
        progress = frame << 12;
        if (frame < 5) {
            g_MagicShell.color = g_MagicCore.color = 0xC00 + (((progress / 5) * -0xC00) >> 12);
        } else {
            g_MagicCore.color = g_MagicShell.color = 0;
        }
        if (!g_BattlePaused) {
            RotMatrixY(8, &g_MagicShellMatrix);
            RotMatrixY(-8, &g_MagicCoreMatrix);
            *(s32*)&g_MagicMorphFlashColor = 0xFF8000;
            MagicMorphVertices(&g_MagicShellModel, g_MagicShellShape, g_MagicShellDeltas, g_MagicMorphLevel);
            MagicMorphVertices(&g_MagicCoreModel, g_MagicCoreShape, g_MagicCoreDeltas, g_MagicMorphLevel);
        }
        goto draw;
    }
    effect->startFrame = EFFECT_DONE;
    return;

draw:
    SetFarColor(0, 0, 0);
    CompMatrix(&g_MagicView, &g_MagicShellMatrix, WORK_MATRIX);
    SetRotMatrix(WORK_MATRIX);
    SetTransMatrix(WORK_MATRIX);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShell, g_cDb->ot, 12, g_BattlePrim);
    CompMatrix(&g_MagicView, &g_MagicCoreMatrix, WORK_MATRIX);
    SetRotMatrix(WORK_MATRIX);
    SetTransMatrix(WORK_MATRIX);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCore, g_cDb->ot, 12, g_BattlePrim);
    g_MagicMorphFlashColor.cd = 0x60;
    *(s32*)&g_MagicMorphFlash[g_MagicMorphFlashIndex].r0 = *(s32*)&g_MagicMorphFlashColor;
    AddPrim(&g_cDb->ot[0xFFF], &g_MagicMorphFlash[g_MagicMorphFlashIndex]);
    g_MagicMorphFlashIndex ^= 1;
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
