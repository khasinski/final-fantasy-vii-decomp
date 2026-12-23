//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x0A];
    /* 0x0A */ u16 navIdx;
    /* 0x0C */ u8 pad0C[0x44];
    /* 0x50 */ u16 mapX;
    /* 0x52 */ u16 mapY;
} CondorUnit;

typedef struct {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ s16 neighbors[3];
    /* 0x26 */ u8 pad26[0x1A];
    /* 0x40 */ s16 minX;
    /* 0x42 */ s16 maxX;
    /* 0x44 */ s16 minY;
    /* 0x46 */ s16 maxY;
    /* 0x48 */ u8 pad48[4];
} CondorNavNode;

extern CondorNavNode g_CondorNavNodes[];

s16 CondorPointInTri(CondorNavNode* node, s16 x, s16 y);
s16 CondorFindNav(CondorUnit* unit);

static inline s16 CondorCheckNavNode(s16 idx, s16 x, s16 y) {
    s16 sx = x + 0x4000;
    s16 sy = y + 0x4000;
    CondorNavNode* node = &g_CondorNavNodes[idx];

    if (sx < node->minX) {
        return -1;
    }
    if (sx > node->maxX) {
        return -1;
    }
    if (sy < node->minY) {
        return -1;
    }
    if (sy > node->maxY) {
        return -1;
    }
    if (CondorPointInTri(node, x, y) != 0) {
        return -1;
    }
    return idx;
}

s16 CondorFindNeighborNav(CondorUnit* unit) {
    s16 res;

    res = CondorCheckNavNode(g_CondorNavNodes[unit->navIdx].neighbors[0], unit->mapX, unit->mapY);
    if (res != -1) {
        return res;
    }
    res = CondorCheckNavNode(g_CondorNavNodes[unit->navIdx].neighbors[1], unit->mapX, unit->mapY);
    if (res != -1) {
        return res;
    }
    res = CondorCheckNavNode(g_CondorNavNodes[unit->navIdx].neighbors[2], unit->mapX, unit->mapY);
    if (res != -1) {
        return res;
    }
    return CondorFindNav(unit);
}
