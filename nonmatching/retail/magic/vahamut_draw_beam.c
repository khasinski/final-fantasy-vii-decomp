//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 scale;
    s16 growth;
    MATRIX* matrix;
    s16 pad1C[2];
} MagicBeamEffect;

// In the scratchpad.
typedef struct {
    SVECTOR vector;
    MATRIX view;
    MATRIX matrix;
} MagicBeamWork;

#define BEAM_LENGTH 15000

extern MagicBeamEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;
extern ModelRenderDesc g_MagicBeamHead;
extern ModelRenderDesc g_MagicBeam;
extern MATRIX g_MagicBeamPlace;
extern MATRIX g_MagicBeamHeadPlace;
extern VECTOR g_MagicBeamHeadScale;
extern VECTOR g_MagicBeamScale;
extern MagicBeamWork* g_MagicBeamWork;

void MagicDrawGlow(void);
void MagicDrawHalo(void);

// vahamut 0x2da8 (1072 bytes), between MagicDrawHalo of vahamut_beam.c and vahamut_start.c.
// Not matching by one instruction: the compiler moves "reach = BEAM_LENGTH" into the delay slot of the test of
// g_BattlePaused. The original loads it at the same place as ours before that pass, but leaves the slot empty.
// The beam grows out of the mouth, leaves halos on its way and draws itself in from behind at the end.
void MagicDrawBeam(void) {
    MagicBeamEffect* effect = CURRENT_EFFECT;
    MagicBeamEffect* child;
    s32 frame;
    s32 reach;
    s32 length;
    s32 t;
    s32 stretch;

    CompMatrix(&g_MagicView, &g_MagicBeamPlace, &g_MagicBeamWork->view);
    if (effect->frame == 0) {
        g_MagicBeamWork->vector.vx = 0x630;
        g_MagicBeamWork->vector.vy = 0;
        g_MagicBeamWork->vector.vz = 0;
        RotMatrixYXZ(&g_MagicBeamWork->vector, &g_MagicBeamPlace);
    }
    frame = effect->frame;
    if (frame < 30) {
        g_MagicBeamHead.color = g_MagicBeam.color = 0;
        t = (frame << 12) / 30;
        length = t * BEAM_LENGTH >> 12;
        reach = length;
        if (!g_BattlePaused && frame % 5 == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHalo)];
            child->matrix = &g_MagicBeamPlace;
            child->pos.vz = length;
        }
    } else if ((frame -= 30) < 5) {
        reach = BEAM_LENGTH;
        t = (frame << 12) / 5;
        length = (-(t * BEAM_LENGTH) >> 12) + BEAM_LENGTH;
        g_MagicBeamHead.color = g_MagicBeam.color = t;
        if (!g_BattlePaused && frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
            g_MagicBeamWork->vector.vx = 0;
            g_MagicBeamWork->vector.vy = 0;
            g_MagicBeamWork->vector.vz = -BEAM_LENGTH;
            ApplyMatrixSV(&g_MagicBeamWork->view, &g_MagicBeamWork->vector, &g_MagicBeamWork->vector);
            child->pos.vx = g_MagicBeamWork->vector.vx + g_MagicBeamWork->view.t[0];
            child->pos.vy = g_MagicBeamWork->vector.vy + g_MagicBeamWork->view.t[1];
            child->pos.vz = g_MagicBeamWork->vector.vz + g_MagicBeamWork->view.t[2];
            child->scale = 0x2000;
        }
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicBeamHeadPlace.t[2] = -reach + 1000;
    CompMatrix(&g_MagicBeamWork->view, &g_MagicBeamHeadPlace, &g_MagicBeamWork->matrix);
    ScaleMatrix(&g_MagicBeamWork->matrix, &g_MagicBeamHeadScale);
    SetRotMatrix(&g_MagicBeamHeadPlace);
    SetTransMatrix(&g_MagicBeamWork->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeamHead, g_cDb->ot, 12, g_MagicPrimBuffer);
    RotMatrixYXZ(&effect->rot, &g_MagicBeamWork->matrix);
    g_MagicBeamWork->matrix.t[0] = 0;
    g_MagicBeamWork->matrix.t[1] = 0;
    g_MagicBeamWork->matrix.t[2] = -reach;
    CompMatrix(&g_MagicBeamWork->view, &g_MagicBeamWork->matrix, &g_MagicBeamWork->matrix);
    stretch = (length << 12) / 1800;
    g_MagicBeamScale.vz = stretch > 0x7FFF ? 0x7FFF : stretch;
    ScaleMatrix(&g_MagicBeamWork->matrix, &g_MagicBeamScale);
    SetRotMatrix(&g_MagicBeamWork->matrix);
    SetTransMatrix(&g_MagicBeamWork->matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBeam, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->rot.vz += 128;
    }
}
