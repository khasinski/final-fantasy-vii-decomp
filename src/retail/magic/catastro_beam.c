//! PSYQ=3.3 CC1=2.6.3
#include "catastro.h"

// The matrix that turns the vertical axis from one point to the other. Returns the distance.
s32 MagicAimBeam(SVECTOR* from, SVECTOR* to, MATRIX* matrix) {
    VECTOR side;
    VECTOR axis = {0, -0x1000, 0, 0};
    VECTOR front;
    s32 length;

    axis.vx = to->vx - from->vx;
    axis.vy = to->vy - from->vy;
    axis.vz = to->vz - from->vz;
    length = SquareRoot0(VectorNormal(&axis, &axis));
    side.vx = axis.vy;
    side.vy = -axis.vx;
    side.vz = 0;
    VectorNormal(&side, &side);
    OuterProduct12(&side, &axis, &front);
    VectorNormal(&front, &front);
    matrix->m[0][0] = side.vx;
    matrix->m[1][0] = side.vy;
    matrix->m[2][0] = side.vz;
    matrix->m[0][1] = axis.vx;
    matrix->m[1][1] = axis.vy;
    matrix->m[2][1] = axis.vz;
    matrix->m[0][2] = front.vx;
    matrix->m[1][2] = front.vy;
    matrix->m[2][2] = front.vz;
    matrix->t[0] = from->vx;
    matrix->t[1] = from->vy;
    matrix->t[2] = from->vz;
    return length;
}
