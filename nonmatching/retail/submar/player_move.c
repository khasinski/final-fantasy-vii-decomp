//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "../../../src/retail/submar/submar.h"
#include "../../../src/retail/submar/gte.h"

// NONMATCHING: the original loads pos.vz earlier and stores it before moveDir.vx is loaded (16 lines differ, 7
// without the registers, same size). That the height reads pos.vy again, not py, keeps the read of moveRot.vx
// from going through the address of pos.vy.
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
    g_SubPlayer.alerts = 0;
    floor = g_SubMapCells[(0x800 - (z >> 12)) / 64 * 64 + ((x >> 12) + 0x800) / 64].floorY << 12;
    minDepth = g_SubMinDepth;
    if ((u32)(x + 0x800000) > 0x1000000 || (u32)(z + 0x800000) > 0x1000000) {
        g_SubPlayer.alerts = g_SubPlayer.alerts | 0x200;
    } else if (y >= floor) {
        if (g_SubPlayer.rot.vx < 0) {
            if (g_SubPlayer.rot.vx < -15) {
                g_SubPlayer.rot.vx = g_SubPlayer.rot.vx + 16;
                g_SubPlayer.heading.vx = g_SubPlayer.heading.vx + 16;
            } else {
                g_SubPlayer.rot.vx = 0;
                g_SubPlayer.heading.vx = 0;
            }
        }
        g_SubPlayer.alerts = g_SubPlayer.alerts | 0x200;
    } else if (y < minDepth) {
        if (g_SubPlayer.rot.vx > 0) {
            if (g_SubPlayer.rot.vx > 15) {
                g_SubPlayer.rot.vx = g_SubPlayer.rot.vx - 16;
                g_SubPlayer.heading.vx = g_SubPlayer.heading.vx - 16;
            } else {
                g_SubPlayer.rot.vx = 0;
                g_SubPlayer.heading.vx = 0;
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
        s32 dy, dz;
        s32 height;
        s32 angle;
        s32 px;
        s32 py;
        u16 sx;
        s16 sy;
        s16 sz;

        py = g_SubPlayer.pos.vy;
        px = g_SubPlayer.pos.vx;
        g_SubSight.pos.vx = px >> 12;
        g_SubSight.pos.vy = py >> 12;
        sy = g_SubPlayer.moveDir.vy;
        sz = g_SubPlayer.moveDir.vz;
        g_SubSight.pos.vz = g_SubPlayer.pos.vz >> 12;
        sx = g_SubPlayer.moveDir.vx;
        g_SubSight.dir.vy = sy;
        g_SubSight.dir.vx = sx;
        g_SubSight.dir.vz = sz;
        // The loop keeps the stores before the loads of the GTE, as in the original.
        do {
            x = (s16)sx;
            dy = (s16)sy;
            dz = (s16)sz;
            gte_ldir(x, dy, dz);
        } while (0);
        dz = 0;
        x = 0;
        height = 0x410000 - g_SubPlayer.pos.vy;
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
                        gte_readmac(x, dy, dz);
                    }
                }
            }
        }
        x += g_SubPlayer.pos.vx >> 12;
        dy += g_SubPlayer.pos.vy >> 12;
        dz += g_SubPlayer.pos.vz >> 12;
        g_SubPlayer.viewPos.vx = x;
        g_SubPlayer.viewPos.vy = dy;
        g_SubPlayer.viewPos.vz = dz;
    }

    g_SubPlayer.cell = SubCellAt(g_SubPlayer.pos.vx >> 12, g_SubPlayer.pos.vz >> 12);
    {
        // Written as a sum, because the original has the number before the address of the table.
        SubMapCell* cell = (SubMapCell*)(g_SubPlayer.cell * sizeof(SubMapCell) + (u32)g_SubMapCells);

        if (cell->flags & SUB_CELL_MINE) {
            if (!(cell->flags & SUB_CELL_EXPLODING)) {
                if ((u32)((g_SubPlayer.pos.vy >> 12) - cell->mineY + 63) < 63) {
                    cell->flags |= SUB_CELL_EXPLODING | 0x80;
                    g_SubPlayer.hp = g_SubPlayer.hp - 0x800;
                    g_SubShake.size = g_SubShake.size + g_SubShake.startSize * 6;
                    g_AkaoCmd.opcode = 0x2B;
                    g_AkaoCmd.params[0] = 0x40;
                    g_AkaoCmd.params[1] = 0x229;
                    AkaoExec();
                }
            }
        }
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
