//! PSYQ=3.3 CC1=2.6.3
#include "common.h"
#include <libgte.h>

#define ONE 4096

void OuterProduct12(VECTOR* v0, VECTOR* v1, VECTOR* v2);
long VectorNormal(VECTOR* v0, VECTOR* v1);

// Makes a frame whose first column is the axis that the rotation m leaves in place.
void EigenMatrix(MATRIX* m, MATRIX* eigen) {
    MATRIX d;
    s32 minor[3 * 3];
    VECTOR v0;
    VECTOR v1;
    VECTOR v2;
    VECTOR axis;
    VECTOR z;
    VECTOR y;
    s32 i;
    s32 j;
    s32 max;
    u32 largest;

    d.m[0][0] = m->m[0][0] - ONE;
    d.m[0][1] = m->m[0][1];
    d.m[0][2] = m->m[0][2];
    d.m[1][0] = m->m[1][0];
    d.m[1][1] = m->m[1][1] - ONE;
    d.m[1][2] = m->m[1][2];
    d.m[2][0] = m->m[2][0];
    d.m[2][1] = m->m[2][1];
    d.m[2][2] = m->m[2][2] - ONE;
    minor[0] = d.m[1][1] * d.m[2][2] - d.m[1][2] * d.m[2][1];
    minor[1] = d.m[1][0] * d.m[2][2] - d.m[0][2] * d.m[2][0];
    minor[2] = d.m[1][0] * d.m[2][1] - d.m[1][1] * d.m[2][0];
    minor[3] = d.m[0][1] * d.m[2][2] - d.m[0][2] * d.m[2][1];
    minor[4] = d.m[0][0] * d.m[2][2] - d.m[0][2] * d.m[2][0];
    minor[5] = d.m[0][0] * d.m[2][1] - d.m[0][1] * d.m[2][0];
    minor[6] = d.m[0][1] * d.m[2][2] - d.m[0][2] * d.m[2][1];
    minor[7] = d.m[0][0] * d.m[1][2] - d.m[0][2] * d.m[1][0];
    minor[8] = d.m[0][0] * d.m[1][1] - d.m[0][1] * d.m[1][0];
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            if (minor[i * 3 + j] < 0) {
                minor[i * 3 + j] = -minor[i * 3 + j];
            }
        }
    }
    largest = 0;
    max = minor[0];
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            if (max < minor[i * 3 + j]) {
                largest = i * 3 + j;
                max = minor[i * 3 + j];
            }
        }
    }
    // the two rows that differ most
    switch (largest) {
    case 6:
    case 7:
    case 8:
        v0.vx = d.m[0][0];
        v0.vy = d.m[0][1];
        v0.vz = d.m[0][2];
        v1.vx = d.m[1][0];
        v1.vy = d.m[1][1];
        v1.vz = d.m[1][2];
        break;
    case 3:
    case 4:
    case 5:
        v0.vx = d.m[0][0];
        v0.vy = d.m[0][1];
        v0.vz = d.m[0][2];
        v1.vx = d.m[2][0];
        v1.vy = d.m[2][1];
        v1.vz = d.m[2][2];
        break;
    case 0:
    case 1:
    case 2:
        v0.vx = d.m[1][0];
        v0.vy = d.m[1][1];
        v0.vz = d.m[1][2];
        v1.vx = d.m[2][0];
        v1.vy = d.m[2][1];
        v1.vz = d.m[2][2];
        break;
    }
    OuterProduct12(&v0, &v1, &v2);
    VectorNormal(&v2, &axis);
    eigen->m[0][0] = axis.vx;
    eigen->m[1][0] = axis.vy;
    eigen->m[2][0] = axis.vz;
    VectorNormal(&v0, &y);
    eigen->m[0][1] = y.vx;
    eigen->m[1][1] = y.vy;
    eigen->m[2][1] = y.vz;
    OuterProduct12(&axis, &y, &v2);
    VectorNormal(&v2, &z);
    eigen->m[0][2] = z.vx;
    eigen->m[1][2] = z.vy;
    eigen->m[2][2] = z.vz;
}

// Whether m is nearly the identity.
s32 IsIdMatrix(MATRIX* m) {
    s32 d[3][3];
    s32 sum;
    s32 i;
    s32 j;

    d[0][0] = m->m[0][0] - ONE;
    d[0][1] = m->m[0][1];
    d[0][2] = m->m[0][2];
    d[1][0] = m->m[1][0];
    d[1][1] = m->m[1][1] - ONE;
    d[1][2] = m->m[1][2];
    d[2][0] = m->m[2][0];
    d[2][1] = m->m[2][1];
    d[2][2] = m->m[2][2] - ONE;
    sum = 0;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            if (d[i][j] < 0) {
                d[i][j] = -d[i][j];
            }
            sum += d[i][j];
        }
    }
    return sum < 20;
}

// Makes n orthonormal from the first two rows of m; the second keeps its direction.
void MatrixNormal_0(MATRIX* m, MATRIX* n) {
    VECTOR x;
    VECTOR y;
    VECTOR z;

    x.vx = m->m[0][0];
    x.vy = m->m[0][1];
    x.vz = m->m[0][2];
    y.vx = m->m[1][0];
    y.vy = m->m[1][1];
    y.vz = m->m[1][2];
    OuterProduct12(&x, &y, &z);
    OuterProduct12(&y, &z, &x);
    VectorNormal(&x, &x);
    VectorNormal(&y, &y);
    VectorNormal(&z, &z);
    n->m[0][0] = x.vx;
    n->m[0][1] = x.vy;
    n->m[0][2] = x.vz;
    n->m[1][0] = y.vx;
    n->m[1][1] = y.vy;
    n->m[1][2] = y.vz;
    n->m[2][0] = z.vx;
    n->m[2][1] = z.vy;
    n->m[2][2] = z.vz;
}

// Makes n orthonormal from the last two rows of m; the second keeps its direction.
void MatrixNormal_1(MATRIX* m, MATRIX* n) {
    VECTOR x;
    VECTOR y;
    VECTOR z;

    y.vx = m->m[1][0];
    y.vy = m->m[1][1];
    y.vz = m->m[1][2];
    z.vx = m->m[2][0];
    z.vy = m->m[2][1];
    z.vz = m->m[2][2];
    OuterProduct12(&y, &z, &x);
    OuterProduct12(&x, &y, &z);
    VectorNormal(&x, &x);
    VectorNormal(&y, &y);
    VectorNormal(&z, &z);
    n->m[0][0] = x.vx;
    n->m[0][1] = x.vy;
    n->m[0][2] = x.vz;
    n->m[1][0] = y.vx;
    n->m[1][1] = y.vy;
    n->m[1][2] = y.vz;
    n->m[2][0] = z.vx;
    n->m[2][1] = z.vy;
    n->m[2][2] = z.vz;
}

// Makes n orthonormal from the outer rows of m; the third keeps its direction.
void MatrixNormal_2(MATRIX* m, MATRIX* n) {
    VECTOR x;
    VECTOR y;
    VECTOR z;

    z.vx = m->m[2][0];
    z.vy = m->m[2][1];
    z.vz = m->m[2][2];
    x.vx = m->m[0][0];
    x.vy = m->m[0][1];
    x.vz = m->m[0][2];
    OuterProduct12(&z, &x, &y);
    OuterProduct12(&y, &z, &x);
    VectorNormal(&x, &x);
    VectorNormal(&y, &y);
    VectorNormal(&z, &z);
    n->m[0][0] = x.vx;
    n->m[0][1] = x.vy;
    n->m[0][2] = x.vz;
    n->m[1][0] = y.vx;
    n->m[1][1] = y.vy;
    n->m[1][2] = y.vz;
    n->m[2][0] = z.vx;
    n->m[2][1] = z.vy;
    n->m[2][2] = z.vz;
}
