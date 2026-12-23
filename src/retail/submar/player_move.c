//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"
#include "gte.h"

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
    floor = g_SubMapCells[(SUB_SEA_HALF - (z >> 12)) / SUB_CELL_SIZE * SUB_MAP_SIDE + ((x >> 12) + SUB_SEA_HALF) / SUB_CELL_SIZE].floorY << 12;
    minDepth = g_SubMinDepth;
    if (SUB_IS_BEYOND(x) || SUB_IS_BEYOND(z)) {
        g_SubPlayer.alerts = g_SubPlayer.alerts | SUB_ALERT_FLOOR_HIT;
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
        g_SubPlayer.alerts = g_SubPlayer.alerts | SUB_ALERT_FLOOR_HIT;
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

        // The loop keeps the stores before the loads of the GTE, as in the original.
        do {
            s16 dirX = g_SubPlayer.moveDir.vx;

            g_SubLight.pos.vx = g_SubPlayer.pos.vx >> 12;
            g_SubLight.pos.vz = g_SubPlayer.pos.vz >> 12;
            g_SubLight.pos.vy = g_SubPlayer.pos.vy >> 12;
            g_SubLight.dir.vx = dirX;
            g_SubLight.dir.vy = g_SubPlayer.moveDir.vy;
            g_SubLight.dir.vz = g_SubPlayer.moveDir.vz;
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
                if (SUB_AT_MINE(g_SubPlayer.pos.vy >> 12, cell)) {
                    cell->flags |= SUB_CELL_EXPLODING | SUB_CELL_BURST_TIME;
                    g_SubPlayer.hp = g_SubPlayer.hp - SUB_MINE_DAMAGE;
                    g_SubShake.size = g_SubShake.size + g_SubShake.startSize * 6;
                    g_AkaoCmd.opcode = AKAO_PLAY_SLOT3;
                    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
                    g_AkaoCmd.params[1] = SUB_SOUND_MINE;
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
