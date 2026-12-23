//! PSYQ=3.3 CC1=2.6.3
#define MAGIC_CAMERA_RECHECK_PAUSE // g_BattlePaused is volatile here too
#include "alex.h"

#define ALONG(from, size, part) ((((part) * (size)) >> 12) + (from))


// The ground sinks in: four frames for each pose of the model, and it stays for a second.
void MagicDrawPit(void) {
    AlexEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 i;
    s32 j;
    s32 cover;
    s32 down; // parts of the length and the width of the pit
    s32 across;

    if (frame == 0) {
        if (!g_BattlePaused) {
            MagicDrawGroundWave();
        }
    } else {
        frame--;
        if (frame < 40) {
            if (frame % 4 == 0) {
                MagicCalcMorphDeltas(&g_MagicPitModel, g_MagicPitPoses[frame / 4], g_MagicPitDeltas);
            }
            j = ((frame % 4 + 1) << 12) / 4;
            MagicApplyMorph(&g_MagicPitModel, g_MagicPitPoses[frame / 4], g_MagicPitDeltas, j);
        } else {
            frame -= 40;
            if (frame >= 60) {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
        ClearOTagR((u_long*)g_MagicPitOt[g_MagicPitPage], 1 << PIT_OT_BITS);
        CompMatrix(&g_MagicView, &g_MagicPitMatrix, &g_MagicPitWork->matrix);
        SetRotMatrix(&g_MagicPitWork->matrix);
        SetTransMatrix(&g_MagicPitWork->matrix);
        SetFarColor(0, 0, 0);
        g_BattlePrim =
            MagicAddHeightCuedPrims(&g_MagicPitModelDesc, g_MagicPitOt[g_MagicPitPage], PIT_OT_BITS, g_BattlePrim);
        AddPrims(&g_cDb->ot[0xFFF], &g_MagicPitOt[g_MagicPitPage][(1 << PIT_OT_BITS) - 1],
                 g_MagicPitOt[g_MagicPitPage]);
        g_MagicPitWork->corners[0].vy = g_MagicPitWork->corners[1].vy = g_MagicPitWork->corners[2].vy =
            g_MagicPitWork->corners[3].vy = 0;
        cover = 0;
        for (i = 0; i < 2; i++) {
            down = (i << 12) / 2;
            g_MagicPitWork->corners[0].vz = g_MagicPitWork->corners[1].vz = ALONG(-5860, 11912, down);
            down = ((i + 1) << 12) / 2;
            g_MagicPitWork->corners[2].vz = g_MagicPitWork->corners[3].vz = ALONG(-5860, 11912, down);
            for (j = 0; j < 2; j++) {
                across = (j << 12) / 2;
                g_MagicPitWork->corners[0].vx = g_MagicPitWork->corners[2].vx = ALONG(-5433, 11357, across);
                across = ((j + 1) << 12) / 2;
                g_MagicPitWork->corners[1].vx = g_MagicPitWork->corners[3].vx = ALONG(-5433, 11357, across);
                RotTransPers4(&g_MagicPitWork->corners[0], &g_MagicPitWork->corners[1], &g_MagicPitWork->corners[2],
                              &g_MagicPitWork->corners[3], (long*)&g_MagicPitCover[g_MagicPitPage][cover].x0,
                              (long*)&g_MagicPitCover[g_MagicPitPage][cover].x1,
                              (long*)&g_MagicPitCover[g_MagicPitPage][cover].x2,
                              (long*)&g_MagicPitCover[g_MagicPitPage][cover].x3, &g_MagicPitWork->depthCue,
                              &g_MagicPitWork->flag);
                if (!(g_MagicPitWork->flag & GTE_CLIP_FLAGS)) {
                    AddPrim(&g_cDb->ot[0xFFF], &g_MagicPitCover[g_MagicPitPage][cover]);
                }
                cover++;
            }
        }
        g_MagicPitPage ^= 1;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
