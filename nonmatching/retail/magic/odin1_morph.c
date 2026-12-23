//! PSYQ=3.3 CC1=2.6.3
// odin1 0x3dc0: BYTE-EXACT in all versions, but only with a dead store: "progress" is never read. The original computes
// the sign of the dividend before "if (frame < 5)" and the rest of the division by 5 after it, so a second division of
// frame << 12 stood before the test and was dropped, all but the sign that both share. What read its value is not known.
// The local pointer to the scratchpad is needed too: it puts the load of the pause flag after the effect.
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
    MATRIX* matrix = WORK_MATRIX;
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
    } else if ((frame -= 20) < 15) {
        // Not used any more: the attack computes the same level, with an easing, into g_MagicMorphLevel. The original
        // still has a part of this division, which it shares with the one below.
        progress = (frame << 12) / 15;
        if (frame < 5) {
            g_MagicShell.color = g_MagicCore.color = 0xC00 + ((((frame << 12) / 5) * -0xC00) >> 12);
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
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    SetFarColor(0, 0, 0);
    CompMatrix(&g_MagicView, &g_MagicShellMatrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShell, g_cDb->ot, 12, g_BattlePrim);
    CompMatrix(&g_MagicView, &g_MagicCoreMatrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_BattlePrim = BattleModelAddPrims(&g_MagicCore, g_cDb->ot, 12, g_BattlePrim);
    g_MagicMorphFlashColor.cd = 0x60;
    *(s32*)&g_MagicMorphFlash[g_MagicMorphFlashIndex].r0 = *(s32*)&g_MagicMorphFlashColor;
    AddPrim(&g_cDb->ot[0xFFF], &g_MagicMorphFlash[g_MagicMorphFlashIndex]);
    g_MagicMorphFlashIndex ^= 1;
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
