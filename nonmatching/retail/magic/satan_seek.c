//! PSYQ=3.3 CC1=2.6.3
// satan 0x4454, one instruction in another place and one more: the original stores the distance first and then sets a0
// and a1, so a basic block ends at that store until the last jump pass. The load of the speed uses the same register as
// the distance and otherwise pulls the store down to it. An empty loop after the store is no answer: then the load of
// the speed comes before a0. Tried without success: the distance stored in each branch (the scheduler moves the store
// above the change of the flags), separate variables, inline functions with and without a result, early exits.
#include "../../../src/retail/magic/satan.h"

extern s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
extern void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);

// satan 0x4454: two instructions. The original ends a basic block after it stores the distance. The bytes are right if
// a test follows whose result is overwritten by the speed, such as "if (length < 0) length = -length;" or any other
// limit of `length` by a constant, so the original probably held one. Which one cannot be seen in the code.
// Byte exact in USA, but each only with code that has no effect; put between the store of the distance and
// "length = spirit->speed": "if (length < 0) length = -length;", "if (length == 0) length = 1;", "if (length > 0x7FFF)
// length = 0x7FFF;", "if (length > spirit->nearDistance) length = spirit->nearDistance;". Also exact: the store of the
// distance in both arms of a second "if (spirit->nearDistance >= length)" right after the first one.
// Two instructions (the load of the speed comes before a0 and a1): the speed set in both arms of a test of the
// distance, of SPIRIT_ARRIVED or of nearDistance; the store of the distance in a do while (0) of its own.
// Worse: two separate ifs in place of the else, the store in the arms of the first if, the store and the speed in the
// arms of a repeated if, a limit in an inline function around the stored value, a switch, the speed through lastSpeed,
// an inline function for the flags with early returns. Not tried: an inline function whose result nobody uses.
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
