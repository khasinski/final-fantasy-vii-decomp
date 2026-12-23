//! PSYQ=3.3

#include <common.h>

typedef struct {
    u16 flags;
    u8 pad2[64];
    u8 lastColDir;
    u8 pad43[5];
    s16 posX;
    s16 posY;
    u8 pad4C[4];
    s16 x;
    s16 y;
    u8 pad54[4];
    s16 velX;
    s16 velY;
} CondorUnit;

typedef struct {
    CondorUnit* unit;
    s32 unk4;
} CondorNearbyEntry;

extern CondorNearbyEntry g_CondorNearbyUnits[];
extern s16 g_CondorNearbyCount;

s16 CondorCheckCollision(CondorUnit* unit, CondorUnit* other, s16 moveDir);

s16 CondorResolveUnitCollision(CondorUnit* unit) {
    s16 hitCount = 0;
    s16 dirMask = 0;
    s16 moveDir;
    s16 i;

    moveDir = 0;
    if (unit->velY != 0) {
        if (unit->velY < 0) {
            moveDir = 1;
        } else {
            moveDir = 2;
        }
    }
    if (unit->velX != 0) {
        if (unit->velX < 0) {
            moveDir |= 4;
        } else {
            moveDir |= 8;
        }
    }

    for (i = 0; i < g_CondorNearbyCount; i++) {
        dirMask |= CondorCheckCollision(unit, g_CondorNearbyUnits[i].unit, moveDir);
        if (dirMask != 0) {
            hitCount++;
        }
    }

    if (dirMask == 0 && hitCount == 0) {
        if ((unit->flags & 8) == 0) {
            return 0x80;
        }
        dirMask = unit->lastColDir;
    }

    if ((dirMask & 3) != 0 && (dirMask & 12) != 0) {
    ret_zero:
        return 0;
    }

    if (moveDir == dirMask) {
        goto ret_zero;
    }

    i = 1;
    switch (dirMask) {
        case 4:
        case 8:
            if (unit->velY < 0) {
                unit->posY--;
                unit->y--;
            }
            if (unit->velY > 0) {
                unit->posY++;
                unit->y++;
            }
            break;

        case 1:
        case 2:
            if (unit->velX < 0) {
                unit->posX--;
                unit->x--;
            }
            if (unit->velX > 0) {
                unit->posX++;
                unit->x++;
            }
            break;

        case 0:
        default:
            i = 0;
            break;
    }

    if (i != 0) {
        unit->lastColDir = dirMask;
        unit->flags |= 8;
    }

    return i;
}
