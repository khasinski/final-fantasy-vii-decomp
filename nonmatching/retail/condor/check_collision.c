//! PSYQ=3.3
#include "condor.h"

#define CONDOR_UP 1
#define CONDOR_DOWN 2
#define CONDOR_LEFT 4
#define CONDOR_RIGHT 8

static inline s32 CondorSpansMeet(s16 a, s16 b, s32 sizeA, s32 sizeB) {
    if (a >= b) {
        return a - sizeA < b;
    } else {
        return b - sizeB < a;
    }
}

static inline s16 CondorBlockUp(s16 x, s16 y, s16 otherX, s16 otherY, s32 width, s32 height, s32 otherHeight) {
    if (y > otherY && otherY == y - height && CondorSpansMeet(x, otherX, width, width)) {
        return 0;
    } else {
        return CONDOR_UP;
    }
}

static inline s16 CondorBlockDown(s16 x, s16 y, s16 otherX, s16 otherY, s32 width, s32 height, s32 otherHeight) {
    if (y < otherY && y == otherY - otherHeight && CondorSpansMeet(x, otherX, width, width)) {
        return 0;
    } else {
        return CONDOR_DOWN;
    }
}

static inline s16 CondorBlockLeft(s16 x, s16 y, s16 otherX, s16 otherY, s32 width, s32 height, s32 otherHeight) {
    if (x > otherX && otherX == x - width && CondorSpansMeet(y, otherY, height, otherHeight)) {
        return 0;
    } else {
        return CONDOR_LEFT;
    }
}

static inline s16 CondorBlockRight(s16 x, s16 y, s16 otherX, s16 otherY, s32 width, s32 height, s32 otherHeight) {
    if (x < otherX) {
        if (x == otherX - width) {
            if (CondorSpansMeet(y, otherY, height, otherHeight)) {
                return 0;
            }
            return CONDOR_RIGHT;
        }
        return CONDOR_RIGHT;
    }
    return CONDOR_RIGHT;
}

// Left: which half of one comparison is shared with the other cases: up and left has its own a - sizeA < b and
// shares the other half with down and left. Giving otherHeight for height in down and left (an idea of the
// permuter) has that shape, but it is wrong: the original takes the height of the unit there.
// The dump of jump2 shows that the compiler shares both halves here too, but in the other order: it merges the half
// a - sizeA < b first and then turns the branch round. In the original the other half was merged first.
// The dump of sched2 has both halves alike in up and left and in down and left: "a - sizeA < b; jump E" and then
// "b - sizeB < a; E:". What follows is a guess from the known order of jump2, not read from a dump. The end of up and
// left, from E on, is merged first. In the next pass the jump of the first half goes to the E of down and left, finds
// the same half there and is merged before the second half is looked at. In the original the first half was not merged
// at that moment, perhaps because the common E was a new label or down and left did not jump to it yet.
// Tried without effect: 14 forms of the left helper times 8 forms of CondorSpansMeet with the others as here (112);
// the same 14 x 8 forms for up, down and left together times 14 forms of the right helper (1568). None is below 4.
// Also b > a - sizeA for a - sizeA < b in one case; worse: the checks written into way and side, one helper with a
// switch over dir.
// The ways that stay open to a unit that goes in a direction and has another one beside it.
s16 CondorCheckCollision(CondorUnit* unit, CondorUnit* other, s16 dir) {
    s16 way;
    s16 side;
    s16 x;
    s16 y;
    s16 otherX;
    s16 otherY;
    s32 height;
    s32 otherHeight;
    s32 width;

    way = dir & (CONDOR_UP | CONDOR_DOWN);
    side = dir & (CONDOR_LEFT | CONDOR_RIGHT);
    x = unit->pos.vx;
    y = unit->pos.vy;
    otherX = other->pos.vx;
    otherY = other->pos.vy;
    height = unit->height;
    otherHeight = other->height;
    width = (u32)(unit->width + other->width) / 2;
    switch (dir) {
    case CONDOR_UP:
        way = CondorBlockUp(x, y, otherX, otherY, width, height, otherHeight);
        break;
    case CONDOR_DOWN:
        way = CondorBlockDown(x, y, otherX, otherY, width, height, otherHeight);
        break;
    case CONDOR_LEFT:
        way = CondorBlockLeft(x, y, otherX, otherY, width, height, otherHeight);
        break;
    case CONDOR_RIGHT:
        way = CondorBlockRight(x, y, otherX, otherY, width, height, otherHeight);
        break;
    case CONDOR_UP | CONDOR_LEFT:
        way = CondorBlockUp(x, y, otherX, otherY, width, height, otherHeight);
        side = CondorBlockLeft(x, y, otherX, otherY, width, height, otherHeight);
        break;
    case CONDOR_UP | CONDOR_RIGHT:
        way = CondorBlockUp(x, y, otherX, otherY, width, height, otherHeight);
        side = CondorBlockRight(x, y, otherX, otherY, width, height, otherHeight);
        break;
    case CONDOR_DOWN | CONDOR_LEFT:
        way = CondorBlockDown(x, y, otherX, otherY, width, height, otherHeight);
        side = CondorBlockLeft(x, y, otherX, otherY, width, height, otherHeight);
        break;
    case CONDOR_DOWN | CONDOR_RIGHT:
        way = CondorBlockDown(x, y, otherX, otherY, width, height, otherHeight);
        side = CondorBlockRight(x, y, otherX, otherY, width, height, otherHeight);
        break;
    }
    return way | side;
}
