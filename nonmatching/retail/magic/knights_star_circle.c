//! PSYQ=3.3 CC1=2.6.3
#include "knights_attack.h"

extern SpriteRenderDesc g_MagicStar;
extern KnightOrbitWork* g_MagicStarWork;

// knights 0x72ac, 5 instructions: the original loads the depth of the sprite and that of the scene into v1 and a1
// (here v0 and v1) and reads the depth again after the store. A loop after the store that never runs
// gives that second load (as in satan_seek), so a new basic block starts there; the two registers still differ.
// It would match with an `if` on the side of the middle of the scene whose two branches both stretch the depth four
// times. We do not accept that: nothing shows that the original had two equal branches.
// Sixteen sprites on a growing circle; the distance from the scene is stretched four times.
void MagicDrawStarCircle(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    MATRIX* m;
    s32 radius;
    s32 i;

    radius = LERP(0, 5000, MagicEaseCamera((effect->frame << 12) / 15, 0x3FF));
    g_MagicStar.frameIndex = effect->frame;
    RotMatrixYXZ(&effect->rot, &g_MagicStarWork->mat);
    for (i = 0; i < 16; i++) {
        g_MagicStarWork->v.vx = (radius * rsin(i << 8)) >> 12;
        g_MagicStarWork->v.vy = 0;
        g_MagicStarWork->v.vz = (radius * rcos(i << 8)) >> 12;
        ApplyMatrixSV(&g_MagicStarWork->mat, &g_MagicStarWork->v, &g_MagicStarWork->v);
        m = MagicSetSpriteMatrix(&g_MagicStarWork->v, 0x2000, 0);
        m->t[2] = (((m->t[2] - g_MagicView.t[2]) * 0x4000) >> 12) + g_MagicView.t[2];
        if (m->t[2] > 0 && m->t[2] < 0x8000) {
            SetTransMatrix(m);
            g_BattlePrim = BattleSpriteAnimAdd(&g_MagicStar, g_cDb->ot, 12, g_BattlePrim);
        }
    }
    if (!g_BattlePaused) {
        if (++effect->frame >= 16) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
