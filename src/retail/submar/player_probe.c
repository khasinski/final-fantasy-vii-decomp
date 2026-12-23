//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"

#ifdef RETAIL_JP

// Looks for a mine and the sea floor at one place near the submarine. The way there is a direction.
s32 SubProbe(s32 dx, s32 dy, s32 dz) {
    s32 pos;
    s32 x, y, z;
    s32 row;
    s32 index;
    SubMapCell* cell;
    s32 alerts;

    x = dx * 64;
    y = dy * 64;
    z = dz * 64;
    pos = g_SubPlayer.pos.vx;
    x += pos;
    y += g_SubPlayer.pos.vy;
    x >>= 12;
    y >>= 12;
    pos = g_SubPlayer.pos.vz;
    z += pos;
    z >>= 12;
    x = (x + 0x800) / SUB_CELL_SIZE;
    if (x < 0) {
        x = 0;
    }
    if (x > SUB_MAP_SIDE - 1) {
        x = SUB_MAP_SIDE - 1;
    }
    row = (0x800 - z) / SUB_CELL_SIZE;
    if (row < 0) {
        row = 0;
    }
    if (row > SUB_MAP_SIDE - 1) {
        row = SUB_MAP_SIDE - 1;
    }
    index = row * SUB_MAP_SIDE + x;
    alerts = 0;
    // Written as a sum, because the original has the number before the address of the table.
    cell = (SubMapCell*)(index * sizeof(SubMapCell) + (u32)g_SubMapCells);
    if (cell->flags & SUB_CELL_MINE) {
        if (cell->flags & SUB_CELL_SONAR) {
            if (!(cell->flags & SUB_CELL_EXPLODING) && (u32)(y - cell->mineY + 63) < 63) {
                alerts = SUB_ALERT_MINE;
            }
        }
    }
    if (g_SubMapCells[index].floorY < y) {
        alerts |= SUB_ALERT_FLOOR_NEAR;
    }
    return alerts;
}

#else // it looks at all places at once, and also ahead

// A place around the submarine, and what the player is warned of when something is there.
typedef struct {
    /* 0x00 */ VECTOR dir;
    /* 0x10 */ s32 y;
    /* 0x14 */ s32 cell;
    /* 0x18 */ s32 alert;
    /* 0x1C */ s32 pad;
} Probe;

typedef struct {
    /* 0x000 */ VECTOR pos;
    /* 0x010 */ SVECTOR right;
    /* 0x018 */ SVECTOR up;
    /* 0x020 */ SVECTOR dir;
    /* 0x028 */ s32 speed;
    /* 0x02C */ s32 alerts;
    /* 0x030 */ Probe near[12];
    /* 0x1B0 */ Probe far[6]; // in the direction of the way
} ProbeWork;

#define PROBE_WORK ((ProbeWork*)0x1F800000)

#define SET_DIR(probe, x, y, z)                                                                    \
    (probe).dir.vx = (x);                                                                          \
    (probe).dir.vy = (y);                                                                          \
    (probe).dir.vz = (z)

#define COPY_AXIS(to, from)                                                                        \
    a = ((s32*)&(from))[0];                                                                        \
    b = ((s32*)&(from))[1];                                                                        \
    ((s32*)&(to))[0] = a;                                                                          \
    ((s32*)&(to))[1] = b

// Takes the column or the row at the border for one outside of the map.
#define CLAMP_CELL(cell)                                                                           \
    low = cell;                                                                                    \
    if (cell < 0) {                                                                                \
        low = 0;                                                                                   \
    }                                                                                              \
    cell = low;                                                                                    \
    index = SUB_MAP_SIDE - 1;                                                                      \
    if (cell < SUB_MAP_SIDE) {                                                                     \
        index = cell;                                                                              \
    }                                                                                              \
    cell = index

// Looks for mines, the sea floor and the border of the sea around the submarine.
void SubProbePlayer(void) {
    ProbeWork* work = PROBE_WORK;
    Probe* probe;
    SubMapCell* cell;
    s32 speed;
    s32 rate;
    s32 a, b;
    s32 x, z;
    s32 low;
    s32 index;
    s32 row;


    s32 dx, dy, dz;
    s32 nx, ny, nz;
    s32 sx, sy, sz;

    a = g_SubPlayer.pos.vx;
    b = g_SubPlayer.pos.vy;
    work->pos.vx = a;
    work->pos.vy = b;
    a = g_SubPlayer.pos.vz;
    work->pos.vz = a;
    COPY_AXIS(work->right, g_SubPlayer.right);
    COPY_AXIS(work->up, g_SubPlayer.up);
    COPY_AXIS(work->dir, g_SubPlayer.dir);
    speed = g_SubPlayer.speed;
    work->speed = speed;
    work->alerts = 0;

    sx = work->up.vx;
    sy = work->up.vy;
    sz = work->up.vz;
    dx = work->dir.vx;
    dy = work->dir.vy;
    dz = work->dir.vz;
    SET_DIR(work->near[0], dx + sx, dy + sy, dz + sz);
    SET_DIR(work->near[1], dx - sx, dy - sy, dz - sz);
    nx = -dx;
    ny = -dy;
    nz = -dz;
    SET_DIR(work->near[2], nx - sx, ny - sy, nz - sz);
    SET_DIR(work->near[3], nx + sx, ny + sy, nz + sz);
    SET_DIR(work->near[4], dx, dy, dz);
    SET_DIR(work->near[5], dx * 2, dy * 2, dz * 2);
    SET_DIR(work->near[6], nx, ny, nz);
    SET_DIR(work->near[7], nx * 2, ny * 2, nz * 2);
    sx = work->right.vx;
    sy = work->right.vy;
    sz = work->right.vz;
    SET_DIR(work->near[8], dx + sx, dy + sy, dz + sz);
    SET_DIR(work->near[9], dx - sx, dy - sy, dz - sz);
    SET_DIR(work->near[10], nx + sx, ny + sy, nz + sz);
    SET_DIR(work->near[11], nx - sx, ny - sy, nz - sz);
    if (speed >= 0) {
        SET_DIR(work->far[0], dx * 32, dy * 32, dz * 32);
        SET_DIR(work->far[1], (dx + sx) * 32, (dy + sy) * 32, (dz + sz) * 32);
        SET_DIR(work->far[2], (dx - sx) * 32, (dy - sy) * 32, (dz - sz) * 32);
    } else {
        SET_DIR(work->far[0], -(dx * 32), -(dy * 32), -(dz * 32));
        SET_DIR(work->far[1], -((dx + sx) * 32), -((dy + sy) * 32), -((dz + sz) * 32));
        SET_DIR(work->far[2], -((dx - sx) * 32), -((dy - sy) * 32), -((dz - sz) * 32));
    }
    rate = g_SubPlayer.speed;
    SET_DIR(work->far[3], dx * rate >> 12, dy * rate >> 12, dz * rate >> 12);
    SET_DIR(work->far[4], (dx + sx) * rate >> 12, (dy + sy) * rate >> 12, (dz + sz) * rate >> 12);
    SET_DIR(work->far[5], (dx - sx) * rate >> 12, (dy - sy) * rate >> 12, (dz - sz) * rate >> 12);
    work->near[0].alert = work->near[1].alert = work->near[2].alert = work->near[3].alert = SUB_ALERT_MINE;
    work->near[4].alert = work->near[5].alert = work->near[6].alert = work->near[7].alert = work->near[8].alert =
        work->near[9].alert = work->near[10].alert = work->near[11].alert =
            SUB_ALERT_MINE | SUB_ALERT_FLOOR_NEAR;
    work->far[3].alert = work->far[0].alert = SUB_ALERT_AHEAD;
    work->far[4].alert = work->far[1].alert = SUB_ALERT_RIGHT;
    work->far[5].alert = work->far[2].alert = SUB_ALERT_LEFT;

    probe = work->near;
    do {
        x = (probe->dir.vx * 64 + work->pos.vx) >> 12;
        z = (probe->dir.vz * 64 + work->pos.vz) >> 12;
        x = (x + 0x800) / SUB_CELL_SIZE;
        CLAMP_CELL(x);
        z = (0x800 - z) / SUB_CELL_SIZE;
        CLAMP_CELL(z);
        probe->cell = z * SUB_MAP_SIDE + x;
        probe->y = (probe->dir.vy * 64 + work->pos.vy) >> 12;
        probe++;
    } while (probe <= &work->near[11]);

    probe = work->near;
    do {
        cell = &g_SubMapCells[probe->cell];
        if (cell->flags & SUB_CELL_MINE) {
            if (cell->flags & SUB_CELL_SONAR) {
                if (!(cell->flags & SUB_CELL_EXPLODING) && (u32)(probe->y - cell->mineY + 63) < 63) {
                    work->alerts |= probe->alert & SUB_ALERT_MINE;
                }
            }
        }
        if (g_SubMapCells[probe->cell].floorY < probe->y) {
            work->alerts |= probe->alert & SUB_ALERT_FLOOR_NEAR;
        }
        probe++;
    } while (probe <= &work->near[11]);

    probe = work->far;
    do {
        index = (probe->dir.vx + work->pos.vx) >> 12;
        row = (probe->dir.vz + work->pos.vz) >> 12;
        index = (index + 0x800) / SUB_CELL_SIZE;
        if (index < 0) {
            work->alerts |= probe->alert;
            index = 0;
        }
        if (index >= SUB_MAP_SIDE) {
            work->alerts |= probe->alert;
            index = SUB_MAP_SIDE - 1;
        }
        row = (0x800 - row) / SUB_CELL_SIZE;
        if (row < 0) {
            work->alerts |= probe->alert;
            row = 0;
        }
        if (row >= SUB_MAP_SIDE) {
            work->alerts |= probe->alert;
            row = SUB_MAP_SIDE - 1;
        }
        probe->cell = row * SUB_MAP_SIDE + index;
        probe->y = (probe->dir.vy + work->pos.vy) >> 12;
        if (g_SubMapCells[probe->cell].floorY < probe->y &&
            g_SubMapCells[probe->cell].floorY < work->pos.vy >> 12) {
            work->alerts |= probe->alert;
        }
        probe++;
    } while (probe <= &work->far[5]);
    g_SubPlayer.alerts |= work->alerts;
}

#endif
