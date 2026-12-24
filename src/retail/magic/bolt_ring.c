//! PSYQ=3.3 CC1=2.6.3

#include "bolt.h"

#define RING_SPIN 0 // the ring does not turn

extern ModelRenderDesc g_MagicBoltRing;

// A ring of lightning that grows for 23 frames. Its texture has sixteen frames of 128x64 on two pages.
void MagicDrawBoltRing(void) {
    MagicBoltEffect* effect = CURRENT_EFFECT;
    MATRIX m;
    VECTOR scale;
    SVECTOR rotation; // unused: left over, MagicDrawRock in bolt_rock.c turns its model by it
    s16 cell = effect->frame & 15;
    s32 frame = cell;

    g_MagicBoltRing.uvOffset = (frame & 1) << 7 | (cell >> 1 & 3) << 14;
    g_MagicBoltRing.tpage = cell >> 3 | BLEND_ADD;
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
        effect->rotation.vx += RING_SPIN;
        effect->rotation.vy += RING_SPIN;
        effect->rotation.vz += RING_SPIN;
        effect->frame++;
    }
}
