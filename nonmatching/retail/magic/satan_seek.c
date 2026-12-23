//! PSYQ=3.3 CC1=2.6.3
#include "../../../src/retail/magic/satan.h"

extern s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
extern void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);

// satan 0x4454: two instructions. The original ends a basic block after it stores the distance. The bytes are right if
// a test follows whose result is overwritten by the speed, such as "if (length < 0) length = -length;" or any other
// limit of `length` by a constant, so the original probably held one. Which one cannot be seen in the code.
// Volatile fields of SatanSpirit (up to three of eight at a time) do not give it.
// Turns the spirit towards its target by no more than it can, and moves it on.
void MagicMoveSpirit(SatanSpirit* spirit) {
    VECTOR axis;
    VECTOR flatAxis;
    MATRIX turn;
    MATRIX tilt;
    s32 angle;
    s32 length;

    spirit->toTarget.vx = spirit->target.vx - spirit->pos.vx;
    spirit->toTarget.vy = spirit->target.vy - spirit->pos.vy;
    spirit->toTarget.vz = spirit->target.vz - spirit->pos.vz;
    length = SquareRoot0(VectorNormal(&spirit->toTarget, &spirit->toTarget));
    if (spirit->nearDistance >= length) {
        if (!(spirit->flags & SPIRIT_NEAR)) {
            spirit->flags |= SPIRIT_ARRIVED;
        }
    } else {
        spirit->flags &= ~(SPIRIT_ARRIVED | SPIRIT_NEAR);
    }
    spirit->distance = length;
    length = spirit->speed;
    spirit->lastSpeed = length;
    angle = MagicGetRotationAxis(&spirit->direction, &spirit->toTarget, &axis);
    spirit->wantedTurn = angle;
    if (spirit->flags & SPIRIT_LIMIT_TURN) {
        if (spirit->maxTurn < angle) {
            angle = spirit->maxTurn;
        }
    }
    spirit->turn = angle;
    MagicRotateAboutAxis(angle, &turn, &axis);
    ApplyMatrixLV(&turn, &spirit->direction, &spirit->direction);
    spirit->lastPos = spirit->pos;
    spirit->pos.vx += (length * spirit->direction.vx) >> 12;
    spirit->pos.vy += (length * spirit->direction.vy) >> 12;
    spirit->pos.vz += (length * spirit->direction.vz) >> 12;
    if (spirit->flags & SPIRIT_FREE_ROLL) {
        MagicRotateAboutAxis(MagicGetRotationAxis(&spirit->front, &spirit->direction, &axis), &spirit->rotation, &axis);
    } else {
        // First about the vertical axis, then up or down.
        axis.vx = spirit->direction.vx;
        axis.vy = 0;
        axis.vz = spirit->direction.vz;
        VectorNormal(&axis, &axis);
        MagicRotateAboutAxis(MagicGetRotationAxis(&spirit->front, &axis, &flatAxis), &turn, &flatAxis);
        MagicRotateAboutAxis(MagicGetRotationAxis(&axis, &spirit->direction, &flatAxis), &tilt, &flatAxis);
        MulMatrix0(&tilt, &turn, &spirit->rotation);
    }
}
