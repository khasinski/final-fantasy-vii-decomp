//! PSYQ=3.3 CC1=2.6.3
#include "satan.h"

typedef struct {
    u32 flags;
    SVECTOR pos;
    SVECTOR prevPos;
    VECTOR dir;
    u8 pad24[0x10];
    SVECTOR targetPos;
    VECTOR toTarget;
    s32 maxTurn;
    s32 turnAngle;
    s32 angleToTarget;
    s32 speed;
    s32 prevSpeed;
    s32 dist;
    s32 arriveDist;
    VECTOR baseDir;
    MATRIX mat;
} SatanRibbonNode;

extern s32 MagicVecAngle(VECTOR* a, VECTOR* b, VECTOR* axis);
extern void MagicAxisAngleMatrix(s32 angle, MATRIX* out, VECTOR* axis);

void MagicStepSatanRibbon(SatanRibbonNode* node) {
    VECTOR axis;
    VECTOR horiz;
    MATRIX rotMat;
    MATRIX pitchMat;
    s32 dist;
    s32 angle;
    s32 speed;

    node->toTarget.vx = node->targetPos.vx - node->pos.vx;
    node->toTarget.vy = node->targetPos.vy - node->pos.vy;
    node->toTarget.vz = node->targetPos.vz - node->pos.vz;
    dist = SquareRoot0(VectorNormal(&node->toTarget, &node->toTarget));
    if (dist <= node->arriveDist) {
        if (!(node->flags & 0x40000000)) {
            node->flags |= 0x80000000;
        }
    } else {
        node->flags &= 0x3FFFFFFF;
    }
    node->dist = dist;

    speed = node->speed;
    node->prevSpeed = speed;
    angle = MagicVecAngle(&node->dir, &node->toTarget, &axis);
    node->angleToTarget = angle;
    if ((node->flags & 0x04000000) && angle > node->maxTurn) {
        angle = node->maxTurn;
    }
    node->turnAngle = angle;
    MagicAxisAngleMatrix(angle, &rotMat, &axis);
    ApplyMatrixLV(&rotMat, &node->dir, &node->dir);

    node->prevPos = node->pos;
    node->pos.vx += (speed * node->dir.vx) >> 12;
    node->pos.vy += (speed * node->dir.vy) >> 12;
    node->pos.vz += (speed * node->dir.vz) >> 12;

    if (node->flags & 0x10000000) {
        MagicAxisAngleMatrix(MagicVecAngle(&node->baseDir, &node->dir, &axis), &node->mat, &axis);
    } else {
        axis.vx = node->dir.vx;
        axis.vy = 0;
        axis.vz = node->dir.vz;
        VectorNormal(&axis, &axis);
        MagicAxisAngleMatrix(MagicVecAngle(&node->baseDir, &axis, &horiz), &rotMat, &horiz);
        MagicAxisAngleMatrix(MagicVecAngle(&axis, &node->dir, &horiz), &pitchMat, &horiz);
        MulMatrix0(&pitchMat, &rotMat, &node->mat);
    }
}
