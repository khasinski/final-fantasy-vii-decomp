//! PSYQ=3.3 CC1=2.6.3
#define MAGIC_CAMERA_RECHECK_PAUSE // g_BattlePaused is volatile here too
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
    VECTOR scale;
    SVECTOR pad10;
    MATRIX matrix;
} MagicHaloWork;

typedef struct {
    SVECTOR vector;
    MATRIX view;
    MATRIX matrix;
} MagicBeamWork;

#define SUMMON 3
#define BEAM_LENGTH 15000
#define MATRIX_WORK ((MATRIX*)0x1F800000)

extern MagicBeamEffect g_BattleEffectSlots[];
extern MATRIX g_MagicView;
extern VECTOR g_MagicPillarScale;
extern SVECTOR g_MagicPillarAngle;
extern ModelRenderDesc g_MagicPillar;
extern MATRIX g_MagicStormMatrix;
extern ModelRenderDesc g_MagicStorm;
extern s32 g_MagicStormFlicker;
extern ModelRenderDesc g_MagicHalo;
extern MATRIX g_MagicHaloPlace;
extern MagicHaloWork* g_MagicHaloWork;
extern ModelRenderDesc g_MagicBeamHead;
extern ModelRenderDesc g_MagicBeam;
extern MATRIX g_MagicBeamPlace;
extern MATRIX g_MagicBeamHeadPlace;
extern VECTOR g_MagicBeamHeadScale;
extern VECTOR g_MagicBeamScale;
extern MagicBeamWork* g_MagicBeamWork;

void MagicDrawGlow(void);

s32 MagicEaseCamera(s32 t, s32 weights);

void MagicDrawPillar(void) {
    MagicBeamEffect* effect = CURRENT_EFFECT;
    s32 fade;
    s32 height;
    s32 angle;

    fade = (effect->frame << 12) / 55;
    height = ((g_BattleModels[SUMMON].rootTrans.vy + 27500) << 12) / 2000;
    g_MagicPillarScale.vy = height > 0x7FFF ? 0x7FFF : height;
    angle = effect->frame * 128;
    g_MagicPillarAngle.vy = angle;
    RotMatrixYXZ(&g_MagicPillarAngle, MATRIX_WORK);
    ScaleMatrix(MATRIX_WORK, &g_MagicPillarScale);
    MATRIX_WORK->t[0] = g_BattleModels[SUMMON].rootTrans.vx;
    MATRIX_WORK->t[1] = g_BattleModels[SUMMON].rootTrans.vy + 2000;
    MATRIX_WORK->t[2] = g_BattleModels[SUMMON].rootTrans.vz;
    CompMatrix(&g_BattleWorldView, MATRIX_WORK, MATRIX_WORK);
    SetRotMatrix(MATRIX_WORK);
    SetTransMatrix(MATRIX_WORK);
    SetFarColor(0, 0, 0);
    g_MagicPillar.color = fade;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicPillar, g_cDb->ot, 12, g_MagicPrimBuffer);
    MulMatrix0(&g_MagicView, &g_MagicStormMatrix, MATRIX_WORK);
    SetRotMatrix(MATRIX_WORK);
    if (g_MagicStormFlicker) {
        g_MagicStorm.color = fade;
    } else {
        g_MagicStorm.color = fade + ((0x1000 - fade) * 256 >> 12);
    }
    g_MagicStormFlicker ^= 1;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicStorm, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= 55) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->pos.vy += effect->rot.vy;
        RotMatrixY(-160, &g_MagicStormMatrix);
    }
}

void MagicDrawHalo(void) {
    MagicBeamEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 scale;

    if (frame < 5) {
        g_MagicHalo.color = 0;
    } else if ((frame -= 5) < 5) {
        g_MagicHalo.color = (frame << 12) / 5;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    CompMatrix(&g_MagicView, effect->matrix, &g_MagicHaloWork->matrix);
    g_MagicHaloPlace.t[2] = -effect->pos.vz;
    CompMatrix(&g_MagicHaloWork->matrix, &g_MagicHaloPlace, &g_MagicHaloWork->matrix);
    scale = MagicEaseCamera((effect->frame << 12) / 10, 0x3FF);
    g_MagicHaloWork->scale.vx = g_MagicHaloWork->scale.vy = g_MagicHaloWork->scale.vz = scale * 0x1200 >> 12;
    ScaleMatrix(&g_MagicHaloWork->matrix, &g_MagicHaloWork->scale);
    SetRotMatrix(&g_MagicHaloWork->matrix);
    SetTransMatrix(&g_MagicHaloWork->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHalo, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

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
