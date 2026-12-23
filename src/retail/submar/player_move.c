//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"
#include "gte.h"

#ifdef RETAIL_JP
#define MINE_DAMAGE 0x1000

void SubDirection(SVECTOR* rot, SVECTOR* dir);
s32 SubProbe(s32 x, s32 y, s32 z);
#else
#define MINE_DAMAGE 0x800
#endif

// Moves the submarine, keeps it between the surface and the floor, finds the place of the floor it
// looks at and loads the tubes.
void SubMovePlayer(void) {
    s32 x, y, z;
    s32 floor;
    s32 minDepth;
    SVECTOR* rot = &g_SubPlayer.rot;
    SubPlayer* player = &g_SubPlayer;

    SubRotPlayer(rot, (MATRIX*)&player->right);
#ifdef RETAIL_JP
    SubDirection(&player->moveRot, &player->moveDir);
#else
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
#endif
    x = player->dir.vx;
    y = player->dir.vy;
    z = player->dir.vz;
    x = (x * g_SubPlayer.speed >> 12) + g_SubPlayer.pos.vx;
    y = (y * g_SubPlayer.speed >> 12) + g_SubPlayer.pos.vy;
    z = (z * g_SubPlayer.speed >> 12) + g_SubPlayer.pos.vz;
    g_SubPlayer.alerts = 0;
    floor = g_SubMapCells[(0x800 - (z >> 12)) / 64 * 64 + ((x >> 12) + 0x800) / 64].floorY << 12;
    minDepth = g_SubMinDepth;
#ifdef RETAIL_JP
    // It stops at the border, at the floor and at the surface.
    if ((u32)(x + 0x800000) > 0x1000000 || (u32)(z + 0x800000) > 0x1000000 || y > 0x400000 || y >= floor ||
        y < minDepth) {
        g_SubPlayer.speedLevel = 9;
        g_SubPlayer.speed = g_SubSpeeds[9];
        g_SubPlayer.alerts |= SUB_ALERT_FLOOR_HIT;
#else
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
#endif
    } else {
        g_SubPlayer.pos.vx = x;
        g_SubPlayer.pos.vy = y;
        g_SubPlayer.pos.vz = z;
    }

    {
        s32 dy, dz;
        s32 height;
        s32 angle;

        // The loop keeps the stores before the loads of the GTE, as in the original.
        do {
            s16 dirX = g_SubPlayer.moveDir.vx;

            g_SubSight.pos.vx = g_SubPlayer.pos.vx >> 12;
            g_SubSight.pos.vz = g_SubPlayer.pos.vz >> 12;
            g_SubSight.pos.vy = g_SubPlayer.pos.vy >> 12;
            g_SubSight.dir.vx = dirX;
            g_SubSight.dir.vy = g_SubPlayer.moveDir.vy;
            g_SubSight.dir.vz = g_SubPlayer.moveDir.vz;
        } while (0);
        x = g_SubPlayer.moveDir.vx;
        dy = g_SubPlayer.moveDir.vy;
        dz = g_SubPlayer.moveDir.vz;
        gte_ldir(x, dy, dz);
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
                    // Always true, but the original has the check.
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
                    g_SubPlayer.hp = g_SubPlayer.hp - MINE_DAMAGE;
                    g_SubShake.size = g_SubShake.size + g_SubShake.startSize * 6;
                    g_AkaoCmd.opcode = 0x2B;
                    g_AkaoCmd.params[0] = 0x40;
                    g_AkaoCmd.params[1] = 0x229;
                    AkaoExec();
                }
            }
        }
    }
#ifdef RETAIL_JP
    // Looks for mines and the floor around the submarine.
    {
        s32 dx = g_SubPlayer.dir.vx;
        s32 dy = g_SubPlayer.dir.vy;
        s32 dz = g_SubPlayer.dir.vz;
        s32 ux = g_SubPlayer.up.vx;
        s32 uy = g_SubPlayer.up.vy;
        s32 uz = g_SubPlayer.up.vz;
        s32 rx, ry, rz;
        s32 alerts;

        alerts = SubProbe(dx + ux, dy + uy, dz + uz) | SubProbe(dx - ux, dy - uy, dz - uz);
        alerts |= SubProbe(-dx + ux, -dy + uy, -dz + uz);
        alerts |= SubProbe(-dx - ux, -dy - uy, -dz - uz);
        alerts &= ~SUB_ALERT_FLOOR_NEAR;
        alerts |= SubProbe(dx, dy, dz);
        alerts |= SubProbe(dx * 2, dy * 2, dz * 2);
        alerts |= SubProbe(-dx, -dy, -dz);
        alerts |= SubProbe(-dx * 2, -dy * 2, -dz * 2);
        rx = g_SubPlayer.right.vx;
        ry = g_SubPlayer.right.vy;
        rz = g_SubPlayer.right.vz;
        alerts |= SubProbe((dx + rx) / 2, (dy + ry) / 2, (dz + rz) / 2);
        alerts |= SubProbe((dx - rx) / 2, (dy - ry) / 2, (dz - rz) / 2);
        alerts |= SubProbe((-dx + rx) / 2, (-dy + ry) / 2, (-dz + rz) / 2);
        alerts |= SubProbe((-dx - rx) / 2, (-dy - ry) / 2, (-dz - rz) / 2);
        g_SubPlayer.alerts |= alerts;
    }
#endif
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

#ifdef RETAIL_JP
// The direction of a movement with two angles.
void SubDirection(SVECTOR* rot, SVECTOR* dir) {
    SubSinCos* pitch = &SUB_SINCOS_PAIR(rot->vx);
    SubSinCos* yaw = &SUB_SINCOS_PAIR(rot->vy);
    s32 pitchCos = pitch->cosine;
    s32 x = pitchCos * yaw->sine;
    s16 yawCos = yaw->cosine;

    dir->vy = -pitch->sine;
    dir->vx = x >> 12;
    dir->vz = pitchCos * yawCos >> 12;
}
#endif
