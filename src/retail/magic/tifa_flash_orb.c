//! PSYQ=3.3 CC1=2.6.3
#include "tifa.h"

extern TifaBlastEffect g_BattleEffectSlots[];

// A ring of light that faces the camera, grows and fades.
void MagicTifaFlashOrb(void) {
    TifaBlastEffect* effect = CURRENT_EFFECT;
    MATRIX* m;
    s32 p;
    u32 base0;
    u32 out0;
    u32 base1;
    u32 out1;

    m = BattleSetBillboardMatrix(&effect->pos, effect->scale, -(effect->scale >> 3));

    if (effect->frame >= effect->fadeStart) {
        p = FADE_PROGRESS(effect, 0x1000);
    } else {
        p = 0;
    }

    base0 = 0x00785858;
    base1 = 0x00280202;
    SetFarColor(0, 0, 0);
    DpqColor((CVECTOR*)&base0, p, (CVECTOR*)&out0);
    DpqColor((CVECTOR*)&base1, p, (CVECTOR*)&out1);

    if (m->t[2] > 0) {
        MagicDrawRingQuad(TIFA_CTX, 32, out0, out1);
    }

    if (effect->frame >= effect->duration) {
        effect->startFrame = EFFECT_DONE;
    }

    if (!g_BattlePaused) {
        effect->scale += effect->scaleVel;
        effect->scaleVel -= effect->scaleVel >> 2;
        effect->frame++;
    }
}
