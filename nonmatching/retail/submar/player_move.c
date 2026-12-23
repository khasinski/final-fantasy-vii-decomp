//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true
#include "../../../src/retail/submar/submar.h"
#include "../../../src/retail/submar/gte.h"
#define SHAKE g_SubShake
extern struct { SVECTOR pos, dir; } g_SubSight;
extern s32 g_SubTubeTime;
#define HEADING g_SubPlayer.heading
#define ALERTS g_SubPlayer.alerts

// Moves the submarine, keeps it between the surface and the floor, finds the place of the floor it
// looks at and loads the tubes.
void SubMovePlayer(void) {
    s32 x, y, z;
    s32 floor;
    s32 minDepth;

    SubRotPlayer(&g_SubPlayer.rot, (MATRIX*)&g_SubPlayer.right);
    {
        u32 entry;
        s32 sine;
        s16 cosine;

        entry = SUB_SINCOS(g_SubPlayer.moveRot.vx);
        sine = entry & 0xFFFF;
        cosine = entry >> 16;
        entry = SUB_SINCOS(g_SubPlayer.moveRot.vy);
        g_SubPlayer.moveDir.vy = -sine;
        g_SubPlayer.moveDir.vx = cosine * (s16)entry >> 12;
        g_SubPlayer.moveDir.vz = cosine * ((s32)entry >> 16) >> 12;
    }
    x = g_SubPlayer.dir.vx;
    y = g_SubPlayer.dir.vy;
    z = g_SubPlayer.dir.vz;
    x = (x * g_SubPlayer.speed >> 12) + g_SubPlayer.pos.vx;
    y = (y * g_SubPlayer.speed >> 12) + g_SubPlayer.pos.vy;
    z = (z * g_SubPlayer.speed >> 12) + g_SubPlayer.pos.vz;
    ALERTS = 0;
    floor = g_SubMapCells[(0x800 - (z >> 12)) / 64 * 64 + ((x >> 12) + 0x800) / 64].floorY << 12;
    minDepth = g_SubMinDepth;
    if ((u32)(x + 0x800000) > 0x1000000 || (u32)(z + 0x800000) > 0x1000000) {
        ALERTS = ALERTS | 0x200;
    } else if (y >= floor) {
        if (g_SubPlayer.rot.vx < 0) {
            if (g_SubPlayer.rot.vx < -15) {
                g_SubPlayer.rot.vx = g_SubPlayer.rot.vx + 16;
                HEADING.vx = HEADING.vx + 16;
            } else {
                g_SubPlayer.rot.vx = 0;
                HEADING.vx = 0;
            }
        }
        ALERTS = ALERTS | 0x200;
    } else if (y < minDepth) {
        if (g_SubPlayer.rot.vx > 0) {
            if (g_SubPlayer.rot.vx > 15) {
                g_SubPlayer.rot.vx = g_SubPlayer.rot.vx - 16;
                HEADING.vx = HEADING.vx - 16;
            } else {
                g_SubPlayer.rot.vx = 0;
                HEADING.vx = 0;
            }
        }
        g_SubPlayer.pos.vx = x;
        g_SubPlayer.pos.vy = minDepth;
        g_SubPlayer.pos.vz = z;
    } else {
        g_SubPlayer.pos.vx = x;
        g_SubPlayer.pos.vy = y;
        g_SubPlayer.pos.vz = z;
    }

    {
#define dx x
#define dy dy_
#define dz dz_
        s32 dx_, dy_, dz_, px, py, pz;
    SVECTOR* v;
    s32 sx, sy, sz;
        s32 height;
        s32 angle;

    sy = g_SubPlayer.moveDir.vy;
    g_SubSight.pos.vx = g_SubPlayer.pos.vx >> 12;
    g_SubSight.pos.vz = g_SubPlayer.pos.vz >> 12;
    py = g_SubPlayer.pos.vy;
    g_SubSight.pos.vy = py >> 12;
    g_SubSight.dir.vy = sy;
    sx = g_SubPlayer.moveDir.vx;
    g_SubSight.dir.vx = sx;
    g_SubSight.dir.vz = sz = g_SubPlayer.moveDir.vz;
#define dirs2
do {
dx = (s16)sx;sy <<= 16; dy = sy >> 16;sz <<= 16; dz = sz >> 16;
gte_ldir(dx,dy,dz);
} while (0);
#ifdef dirs2
#elif defined(dirs)
        gte_mtc2(g_SubSight.dir.vx, 9);
        gte_mtc2(g_SubSight.dir.vy, 10);
        gte_mtc2(g_SubSight.dir.vz, 11);
#else
        gte_ldir(dx, dy, dz);
#endif
        dz = 0; dx = 0;
        height = 0x410000 - py;
        dy = height >> 12;
        angle = -g_SubPlayer.moveRot.vx % 4096;
        if (angle > 0 && angle < 0x400) {
            angle = (s16)SUB_SINCOS(angle);
            if (angle != 0) {
                angle = height / angle;
                if (angle < 0x7FFF) {
                    gte_mtc2(angle, 8);
                    gte_gpf12();
                    __asm__ volatile("nop; cfc2 %0,$31; nop" : "=r"(angle));
                    if (((angle & 0xFFF) >> 12) == 0) {
                        gte_readmac(dx, dy, dz);
                    }
                }
            }
        }
        dx += g_SubPlayer.pos.vx >> 12;
        dy += g_SubPlayer.pos.vy >> 12;
        dz += g_SubPlayer.pos.vz >> 12;
        g_SubPlayer.viewPos.vx = dx;
        g_SubPlayer.viewPos.vy = dy;
        g_SubPlayer.viewPos.vz = dz;
    }

    g_SubPlayer.cell = SubCellAt(g_SubPlayer.pos.vx >> 12, g_SubPlayer.pos.vz >> 12);
    {
        SubMapCell* cell = &g_SubMapCells[g_SubPlayer.cell];

        if (cell->flags & SUB_CELL_MINE) {
            if (!(cell->flags & SUB_CELL_EXPLODING)) {
        if ((u32)((g_SubPlayer.pos.vy >> 12) - cell->mineY + 63) < 63) {
            cell->flags |= SUB_CELL_EXPLODING | 0x80;
            g_SubPlayer.hp = g_SubPlayer.hp - 0x800;
            SHAKE.size = SHAKE.size + SHAKE.startSize * 6;
            g_AkaoCmd.opcode = 0x2B;
            g_AkaoCmd.params[0] = 0x40;
            g_AkaoCmd.params[1] = 0x229;
            AkaoExec();
        }}}
    }
    {
        s32 i;
        u32 state;
        s32 value;
        s32 left;

        for (i = 0; i < SUB_TUBES; i++) {
            value = g_SubPlayer.tubes[i];
            state = (u32)value >> 16 << 16;
            switch (state) {
            case 0:
                value = g_SubTubeTime | SUB_TUBE_LOADING;
                break;
            case SUB_TUBE_LOADING:
                left = (value & 0xFFFF) - 1;
                if (left <= 0) {
                    value = SUB_TUBE_READY;
                } else {
                    value = (left & 0xFFFF) | state;
                }
                break;
            }
            g_SubPlayer.tubes[i] = value;
        }
    }
}
