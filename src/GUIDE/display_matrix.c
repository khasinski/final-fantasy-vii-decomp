//! PSYQ=4.0
#include "display.h"

// A parent of 1 is stored, but has no node to link back from.
void GsInitCoordinate2(DisplayNode* parent, DisplayNode* node) {
    node->local = g_IdentityMatrix;
    node->parent = parent;
    node->updated = 0;
    if (parent != NULL && parent != (DisplayNode*)1) {
        node->parent->child = node;
    }
}

void GsInitCoord2param(DisplayNodeParam* param) {
    param->rotation.vx = param->rotation.vy = param->rotation.vz = 0;
    param->scale.vx = param->scale.vy = param->scale.vz = 4096;
    param->translation.vx = param->translation.vy = param->translation.vz = 0;
}

void GsSetLsMatrix(MATRIX* matrix) {
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
}

void GsSetLightMatrix(MATRIX* matrix) {
    MATRIX light = g_LightMatrix;

    PushMatrix();
    MulMatrix(&light, matrix);
    PopMatrix();
    SetLightMatrix(&light);
}

void GsSetLightMatrix2(MATRIX* matrix) { SetLightMatrix(MulMatrix2(&g_LightMatrix, matrix)); }

// result = left * right
void GsMulCoord0(MATRIX* left, MATRIX* right, MATRIX* result) {
    ApplyMatrixLV(left, (VECTOR*)right->t, (VECTOR*)result->t);
    MulMatrix0(left, right, result);
    result->t[0] += left->t[0];
    result->t[1] += left->t[1];
    result->t[2] += left->t[2];
}

// right = left * right
void GsMulCoord2(MATRIX* left, MATRIX* right) {
    VECTOR moved;

    ApplyMatrixLV(left, (VECTOR*)right->t, &moved);
    MulMatrix2(left, right);
    right->t[0] = moved.vx + left->t[0];
    right->t[1] = moved.vy + left->t[1];
    right->t[2] = moved.vz + left->t[2];
}

// left = left * right
void GsMulCoord3(MATRIX* left, MATRIX* right) {
    VECTOR moved;

    ApplyMatrixLV(left, (VECTOR*)right->t, &moved);
    MulMatrix(left, right);
    left->t[0] = moved.vx + left->t[0];
    left->t[1] = moved.vy + left->t[1];
    left->t[2] = moved.vz + left->t[2];
}

void GuidePrintRotation(MATRIX* matrix) {
    printf("(%d %d %d) (%d %d %d) (%d %d %d)\n", matrix->m[0][0], matrix->m[0][1], matrix->m[0][2], matrix->m[1][0],
           matrix->m[1][1], matrix->m[1][2], matrix->m[2][0], matrix->m[2][1], matrix->m[2][2]);
}

void GuidePrintTranslation(MATRIX* matrix) { printf("(%d %d %d)\n", matrix->t[0], matrix->t[1], matrix->t[2]); }
