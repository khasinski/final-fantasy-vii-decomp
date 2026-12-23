#ifndef MAGIC_SATAN_SEEK_H
#define MAGIC_SATAN_SEEK_H

#include "effect.h"

#define SPIRIT_ARRIVED 0x80000000
#define SPIRIT_NEAR 0x40000000
#define SPIRIT_FREE_ROLL 0x10000000
#define SPIRIT_LIMIT_TURN 0x04000000

typedef struct {
    s32 flags;
    SVECTOR pos;
    SVECTOR lastPos;
    VECTOR direction;
    s32 pad24[4];
    SVECTOR target;
    VECTOR toTarget;
    s32 maxTurn;
    s32 turn;
    s32 wantedTurn;
    s32 speed;
    s32 lastSpeed;
    s32 distance;
    s32 nearDistance;
    VECTOR front; // of the model
    MATRIX rotation;
} MagicSpirit;

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);
void MagicMoveSpirit(MagicSpirit* spirit);

#endif
