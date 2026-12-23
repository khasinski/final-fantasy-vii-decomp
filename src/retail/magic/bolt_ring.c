//! PSYQ=3.3 CC1=2.6.3

#include "bolt.h"

extern ModelRenderDesc g_MagicBoltRing;

// A ring of lightning that grows for 23 frames. Its texture has sixteen frames of 128x64 on two pages.
void MagicDrawBoltRing(void) {
    MagicBoltEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX m;
    VECTOR scale;
    SVECTOR unused; // the original reserves this space
    s16 cell = effect->frame & 15;
    s32 frame = cell;

    g_MagicBoltRing.uvOffset = (frame & 1) << 7 | (cell >> 1 & 3) << 14;
    g_MagicBoltRing.tpage = cell >> 3 | 0x20;
    scale.vx = scale.vy = scale.vz = effect->frame * 0x2800 / 23;
    frame = effect->frame;
    if (frame < 15) {
        g_MagicBoltRing.color = 128;
    } else {
        frame -= 15;
        if (frame < 8) {
            g_MagicBoltRing.color = -(frame * 128) / 8 + 128;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    RotMatrixYXZ(&effect->rotation, &m);
    m.t[0] = effect->pos.vx;
    m.t[1] = effect->pos.vy;
    m.t[2] = effect->pos.vz;
    ScaleMatrix(&m, &scale);
    CompMatrix(&g_BattleWorldView.m, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBoltRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->rotation.vx += 0;
        effect->rotation.vy += 0;
        effect->rotation.vz += 0;
        effect->frame++;
    }
}
