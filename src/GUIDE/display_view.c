//! PSYQ=4.0
#include "display.h"
#include "guide.h"

void GuideRotateRoll(MATRIX* matrix, s32 angle);
void GuideScaleView(GuideView* view, GuideView* scaled);
void GuideAxisMatrix(MATRIX* matrix, s16 sine, s16 cosine, u8 axis);
void GuideNodeToWorld(DisplayNode* node, MATRIX* matrix);

// Returns 1, with only the roll applied, when the eye is at the target.
s32 GuideSetView(GuideView* view) {
    GuideView scaled;
    MATRIX turn;
    MATRIX inverse;
    MATRIX unused; // only its stack space remains in the original
    VECTOR eye;
    s32 distance, side, sine, cosine;

    g_ViewMatrix = g_ScreenMatrix;
    GuideRotateRoll(&g_ViewMatrix, -view->roll);
    GuideScaleView(view, &scaled);
    distance = SquareRoot0((scaled.targetX - scaled.eyeX) * (scaled.targetX - scaled.eyeX) +
                           (scaled.targetY - scaled.eyeY) * (scaled.targetY - scaled.eyeY) +
                           (scaled.targetZ - scaled.eyeZ) * (scaled.targetZ - scaled.eyeZ));
    if (distance == 0) {
        return 1;
    }
    side = scaled.eyeY - scaled.targetY;
    sine = -(side * 4096 / distance);
    side = SquareRoot0((scaled.targetX - scaled.eyeX) * (scaled.targetX - scaled.eyeX) +
                       (scaled.targetZ - scaled.eyeZ) * (scaled.targetZ - scaled.eyeZ));
    cosine = side * 4096 / distance;
    GuideAxisMatrix(&turn, sine, cosine, 'x');
    MulMatrix(&g_ViewMatrix, &turn);
    if (side) {
        distance = side;
        side = scaled.targetX - scaled.eyeX;
        sine = side * 4096 / distance;
        side = scaled.targetZ - scaled.eyeZ;
        cosine = side * 4096 / distance;
        GuideAxisMatrix(&turn, -sine, cosine, 'y');
        MulMatrix(&g_ViewMatrix, &turn);
    }
    eye.vx = -view->eyeX;
    eye.vy = -view->eyeY;
    eye.vz = -view->eyeZ;
    ApplyMatrixLV(&g_ViewMatrix, &eye, (VECTOR*)g_ViewMatrix.t);
    if (view->parent) {
        GuideNodeToWorld(view->parent, &turn);
        TransposeMatrix(&turn, &inverse);
        ApplyMatrixLV(&inverse, (VECTOR*)turn.t, &eye);
        inverse.t[0] = -eye.vx;
        inverse.t[1] = -eye.vy;
        inverse.t[2] = -eye.vz;
        GsMulCoord2(&g_ViewMatrix, &inverse);
        g_ViewMatrix = inverse;
    }
    g_ViewMatrixCopy = g_ViewMatrix;
    return 0;
}
