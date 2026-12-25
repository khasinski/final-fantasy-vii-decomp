//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_private.h"
#include <psxsdk/inline_o.h>

// unused. Copies a matrix a member at a time, the rotation by columns.
static void BattleCopyMatrix(MATRIX* dst, MATRIX* src) {
    dst->m[0][0] = src->m[0][0];
    dst->m[1][0] = src->m[1][0];
    dst->m[2][0] = src->m[2][0];
    dst->m[0][1] = src->m[0][1];
    dst->m[1][1] = src->m[1][1];
    dst->m[2][1] = src->m[2][1];
    dst->m[0][2] = src->m[0][2];
    dst->m[1][2] = src->m[1][2];
    dst->m[2][2] = src->m[2][2];
    dst->t[0] = src->t[0];
    dst->t[1] = src->t[1];
    dst->t[2] = src->t[2];
}

// unused
void BattleSetViewMatrix(MATRIX* m, SVECTOR* pos, SVECTOR* rot) {
    RotMatrix(rot, m);
    gte_SetRotMatrix(m);
    gte_ldv0(pos);
    gte_rtv0();
    gte_stlvnl(m->t);
    m->t[0] = -m->t[0];
    m->t[1] = -m->t[1];
    m->t[2] = -m->t[2];
}

void BattleLookAt(MATRIX* m, SVECTOR* eye, SVECTOR* target, VECTOR* up) {
    VECTOR d;
    VECTOR x;
    VECTOR y;
    VECTOR z;
    s32 val;

    d.vx = target->vx - eye->vx;
    d.vy = target->vy - eye->vy;
    d.vz = target->vz - eye->vz;
    VectorNormal(&d, &z);

    if (z.vz == up->vz) {
        z.vz++;
    }

    gte_ldopv1(&z);
    gte_ldopv2(up);
    gte_op12();
    gte_stlvnl(&d);
    VectorNormal(&d, &x);

    gte_ldopv1(&z);
    gte_ldopv2(&x);
    gte_op12();
    gte_stlvnl(&d);
    VectorNormal(&d, &y);

    val = x.vx;
    m->m[0][0] = val;
    val = x.vy;
    m->m[0][1] = val;
    val = x.vz;
    m->m[0][2] = val;
    val = y.vx;
    m->m[1][0] = val;
    val = y.vy;
    m->m[1][1] = val;
    val = y.vz;
    m->m[1][2] = val;
    val = z.vx;
    m->m[2][0] = val;
    val = z.vy;
    m->m[2][1] = val;
    val = z.vz;
    m->m[2][2] = val;

    gte_SetRotMatrix(m);
    gte_ldv0(eye);
    gte_rtv0();
    gte_stlvnl(m->t);
    m->t[0] = -m->t[0];
    m->t[1] = -m->t[1];
    m->t[2] = -m->t[2];
}

// unused. BattleLookAt without the last step: the translation is the rotated position of the eye and not its negative.
void BattleLookAtNoNegate(MATRIX* m, SVECTOR* eye, SVECTOR* target, VECTOR* up) {
    VECTOR d;
    VECTOR x;
    VECTOR y;
    VECTOR z;
    s32 val;

    d.vx = target->vx - eye->vx;
    d.vy = target->vy - eye->vy;
    d.vz = target->vz - eye->vz;
    VectorNormal(&d, &z);

    if (z.vz == up->vz) {
        z.vz++;
    }

    gte_ldopv1(&z);
    gte_ldopv2(up);
    gte_op12();
    gte_stlvnl(&d);
    VectorNormal(&d, &x);

    gte_ldopv1(&z);
    gte_ldopv2(&x);
    gte_op12();
    gte_stlvnl(&d);
    VectorNormal(&d, &y);

    val = x.vx;
    m->m[0][0] = val;
    val = x.vy;
    m->m[0][1] = val;
    val = x.vz;
    m->m[0][2] = val;
    val = y.vx;
    m->m[1][0] = val;
    val = y.vy;
    m->m[1][1] = val;
    val = y.vz;
    m->m[1][2] = val;
    val = z.vx;
    m->m[2][0] = val;
    val = z.vy;
    m->m[2][1] = val;
    val = z.vz;
    m->m[2][2] = val;

    gte_SetRotMatrix(m);
    gte_ldv0(eye);
    gte_rtv0();
    gte_stlvnl(m->t);
}
