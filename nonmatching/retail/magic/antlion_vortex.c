//! PSYQ=3.5
#include "antlion.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} AntlionVortexEffect;

extern AntlionVortexEffect g_BattleEffectSlots[];

void MagicUpdateVortex(void) {
    AntlionVortexEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = slot->frame;
    s32 fade;
    s32 depth;
    MATRIX mat;

    if (frame < 30) {
        fade = 0x1000 - (frame << 12) / 30;
    } else {
        frame -= 30;
        if (frame < 60) {
            fade = 0;
        } else {
            frame -= 60;
            if (frame < 30) {
                fade = (frame << 12) / 30;
            } else {
                slot->state = -1;
                return;
            }
        }
    }

    RotMatrix(&g_MagicVortexRot0, &mat);
    mat.t[0] = mat.t[1] = mat.t[2] = 0;
    CompMatrix(&g_MagicView, &mat, &mat);
    depth = (((fade - 0x1000) << 11) >> 12) + 0x1000;
    MagicDrawVortexLayer(&mat, depth);
    g_MagicVortexRot0.vy += 0x100;

    RotMatrix(&g_MagicVortexRot1, &mat);
    mat.t[0] = mat.t[1] = mat.t[2] = 0;
    CompMatrix(&g_MagicView, &mat, &mat);
    MagicDrawVortexLayer(&mat, depth);
    g_MagicVortexRot1.vy += 0x80;

    if (!g_BattlePaused) {
        slot->frame++;
    }
}

s32 MagicGetPitHeight(SVECTOR* pos) {
    s32 dist;
    s32 ring;
    s32 rem;

    if (g_MagicPitScale == 0) {
        return 0;
    }

    dist = (SquareRoot0(pos->vx * pos->vx + (pos->vz - g_MagicPlace.t[2]) * (pos->vz - g_MagicPlace.t[2])) / 64 << 12) /
           g_MagicPitScale;
    ring = dist / 4;
    if (ring < 16) {
        rem = (dist - ring * 4) << 12;
        return g_MagicPitMesh->verts[ring][0].vy +
               (((g_MagicPitMesh->verts[ring + 1][0].vy - g_MagicPitMesh->verts[ring][0].vy) * (rem / 4)) >> 12);
    }
    return 0;
}
