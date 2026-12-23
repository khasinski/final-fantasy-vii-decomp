//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define VERTEX_COUNT 274

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14[6];
} MagicClockEffect;

extern MagicClockEffect g_BattleEffectSlots[];
extern SVECTOR g_MagicVertices[VERTEX_COUNT]; // of the model as it is drawn
extern SVECTOR g_MagicOpenShape[VERTEX_COUNT];
extern SVECTOR g_MagicFlatShape[VERTEX_COUNT];
extern SVECTOR g_MagicSpin;
extern ModelRenderDesc g_MagicShell;
extern ModelRenderDesc g_MagicHand;
extern SVECTOR g_MagicVertexSpeeds[VERTEX_COUNT];
extern s16 g_MagicTargets;
extern MATRIX g_MagicMatrix;

void OuterProduct12(VECTOR* a, VECTOR* b, VECTOR* out);

void MagicBeginMorph(SVECTOR* from, SVECTOR* to, s32 frames) {
    s32 i;

    for (i = 0; i < VERTEX_COUNT; from++, to++, i++) {
        g_MagicVertexSpeeds[i].vx = (to->vx - from->vx) / frames;
        g_MagicVertexSpeeds[i].vy = (to->vy - from->vy) / frames;
        g_MagicVertexSpeeds[i].vz = (to->vz - from->vz) / frames;
    }
}

void MagicStepMorph(SVECTOR* vertices) {
    s32 i;

    for (i = 0; i < VERTEX_COUNT; vertices++, i++) {
        vertices->vx += g_MagicVertexSpeeds[i].vx;
        vertices->vy += g_MagicVertexSpeeds[i].vy;
        vertices->vz += g_MagicVertexSpeeds[i].vz;
    }
}

// The clock flies to the targets, turns to the camera and is blown up.
void MagicDrawClock(void) {
    MATRIX view;
    MATRIX matrix;
    SVECTOR rotation;
    VECTOR scale;
    VECTOR right;
    VECTOR down;
    VECTOR front;
    MagicClockEffect* effect = CURRENT_EFFECT;
    s32 frame;
    s32 color;
    s32 flags;
    s32 i;

    frame = effect->frame;
    if (frame < 30) {
        if (!g_BattlePaused) {
            if (frame == 0) {
                MagicBeginMorph(g_MagicVertices, g_MagicOpenShape, 30);
            }
            MagicStepMorph(g_MagicVertices);
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
        }
        color = 0;
        flags = 0;
        scale.vx = scale.vy = scale.vz = 0x1000;
    } else {
        frame -= 30;
        if (frame < 15) {
            color = 0;
            flags = 0;
            scale.vx = scale.vy = scale.vz = 0x1000;
        } else {
            frame -= 15;
            if (frame < 15) {
                if (!g_BattlePaused) {
                    if (frame == 0) {
                        MagicBeginMorph(g_MagicVertices, g_MagicFlatShape, 15);
                        for (i = 0; i < 10; i++) {
                            if ((g_MagicTargets >> i) & 1) {
                                BattleQueueTargetImpact(i);
                            }
                        }
                        g_MagicSpin.vx = g_MagicSpin.vy = g_MagicSpin.vz = 0;
                    }
                    MagicStepMorph(g_MagicVertices);
                    g_MagicSpin.vx += 260;
                    g_MagicSpin.vy += 135;
                }
                flags = 8;
                color = (frame << 12) / 15;
                scale.vx = scale.vy = scale.vz = frame * 0x3000 / 15 + 0x1000;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    g_MagicMatrix.t[0] = effect->pos.vx;
    g_MagicMatrix.t[1] = effect->pos.vy;
    g_MagicMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicMatrix, &view);
    frame = effect->frame;
    if (frame >= 30) {
        frame -= 30;
        if (frame < 15) {
            right.vx = ((frame << 12) + view.m[0][0] * (15 - frame)) / 15;
            right.vy = view.m[1][0] * (15 - frame) / 15;
            right.vz = view.m[2][0] * (15 - frame) / 15;
            VectorNormal(&right, &right);
            view.m[0][0] = right.vx;
            view.m[1][0] = right.vy;
            view.m[2][0] = right.vz;
            down.vx = view.m[0][1] * (15 - frame) / 15;
            down.vy = view.m[1][1];
            down.vz = view.m[2][1];
            VectorNormal(&down, &down);
            view.m[0][1] = down.vx;
            view.m[1][1] = down.vy;
            view.m[2][1] = down.vz;
            OuterProduct12(&right, &down, &front);
            VectorNormal(&front, &front);
            view.m[0][2] = front.vx;
            view.m[1][2] = front.vy;
            view.m[2][2] = front.vz;
        } else {
            right.vx = view.m[0][0] = 0x1000;
            right.vz = view.m[2][0] = 0;
            right.vy = view.m[1][0] = 0;
            down.vx = 0;
            down.vy = view.m[1][1];
            down.vz = view.m[2][1];
            VectorNormal(&down, &down);
            view.m[0][1] = down.vx;
            view.m[1][1] = down.vy;
            view.m[2][1] = down.vz;
            OuterProduct12(&right, &down, &front);
            VectorNormal(&front, &front);
            view.m[0][2] = front.vx;
            view.m[1][2] = front.vy;
            view.m[2][2] = front.vz;
            RotMatrixYXZ(&g_MagicSpin, &matrix);
            MulMatrix(&view, &matrix);
        }
    }
    ScaleMatrix(&view, &scale);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicShell.flags = flags | 0x80;
    g_MagicShell.color = color;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShell, g_cDb->ot, 12, g_MagicPrimBuffer);
    rotation.vx = rotation.vy = 0;
    rotation.vz = -(effect->frame << 8);
    RotMatrixYXZ(&rotation, &matrix);
    matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
    CompMatrix(&view, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicHand.flags = flags | 0x80;
    g_MagicHand.color = color;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicHand, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
