//! PSYQ=3.3 CC1=2.6.3
// escape: the function at 0x9C of the overlay; two strength-reduced variables have each other's stack slot, and
// the address of the first grid point is kept in a variable of its own that the original does not have.
#include "escape.h"

extern POLY_F4 g_MagicEscapeFadePoly[2];

void MagicEscapeInit(void) {
    s32 y;
    s32 x;
    s32 idx;
    s32 vx;
    s32 vy;

    for (y = 0; y < 10; y++) {
        g_BattleModels[y].specialFlags = (g_BattleModels[y].specialFlags & 0x7F) | 2;
    }

    for (y = 0; y < 22; y++) {
        for (x = 0; x < 41; x++) {
            g_MagicEscapeGrid[y][x].distance =
                SquareRoot0((x * 8 - 160) * (x * 8 - 160) + (y * 8 - 120) * (y * 8 - 120));
        }
    }

    for (y = 0, idx = 0; y < 21; y++) {
        vy = y * 2 - 32;
        for (x = 0; x < 40; x++) {
            vx = x * 2 - 42;
            g_MagicEscapeTiles[idx].rot.vx = g_MagicEscapeTiles[idx].rot.vy = g_MagicEscapeTiles[idx].rot.vz = 0;
            g_MagicEscapeTiles[idx].rotVel.vx = (rand() & 0x3FF) - 512;
            g_MagicEscapeTiles[idx].rotVel.vy = (rand() & 0x3FF) - 512;
            g_MagicEscapeTiles[idx].rotVel.vz = (rand() & 0x3FF) - 512;

            g_MagicEscapeTiles[idx].pos.vx = g_MagicEscapeTiles[idx].pos.vy = g_MagicEscapeTiles[idx].pos.vz = 0;
            g_MagicEscapeTiles[idx].vel.vx = vx + (rand() & 3);
            g_MagicEscapeTiles[idx].vel.vy = vy + (rand() & 3);
            g_MagicEscapeTiles[idx].vel.vz = rand() | 0xFF80;

            SetPolyFT4(&g_MagicEscapeTiles[idx].poly[0]);
            setRGB0(&g_MagicEscapeTiles[idx].poly[0], 128, 128, 128);
            SetPolyFT4(&g_MagicEscapeTiles[idx].poly[1]);
            setRGB0(&g_MagicEscapeTiles[idx].poly[1], 128, 128, 128);

            if (x < 20) {
                g_MagicEscapeTiles[idx].poly[0].u0 = g_MagicEscapeTiles[idx].poly[1].u0 =
                    g_MagicEscapeTiles[idx].poly[0].u2 = g_MagicEscapeTiles[idx].poly[1].u2 = x * 8;
                g_MagicEscapeTiles[idx].poly[0].u1 = g_MagicEscapeTiles[idx].poly[1].u1 =
                    g_MagicEscapeTiles[idx].poly[0].u3 = g_MagicEscapeTiles[idx].poly[1].u3 = x * 8 + 8;
                g_MagicEscapeTiles[idx].poly[0].tpage = GetTPage(2, 0, 0x300, 0);
                g_MagicEscapeTiles[idx].poly[1].tpage = GetTPage(2, 0, 0x300, 0);
            } else {
                g_MagicEscapeTiles[idx].poly[0].u0 = g_MagicEscapeTiles[idx].poly[1].u0 =
                    g_MagicEscapeTiles[idx].poly[0].u2 = g_MagicEscapeTiles[idx].poly[1].u2 = (x - 20) * 8;
                g_MagicEscapeTiles[idx].poly[0].u1 = g_MagicEscapeTiles[idx].poly[1].u1 =
                    g_MagicEscapeTiles[idx].poly[0].u3 = g_MagicEscapeTiles[idx].poly[1].u3 = (x - 20) * 8 + 8;
                g_MagicEscapeTiles[idx].poly[0].tpage = GetTPage(2, 0, 0x280, 0x100);
                g_MagicEscapeTiles[idx].poly[1].tpage = GetTPage(2, 0, 0x280, 0x100);
            }

            g_MagicEscapeTiles[idx].poly[0].v0 = g_MagicEscapeTiles[idx].poly[1].v0 =
                g_MagicEscapeTiles[idx].poly[0].v1 = g_MagicEscapeTiles[idx].poly[1].v1 = y * 8;
            g_MagicEscapeTiles[idx].poly[0].v2 = g_MagicEscapeTiles[idx].poly[1].v2 =
                g_MagicEscapeTiles[idx].poly[0].v3 = g_MagicEscapeTiles[idx].poly[1].v3 = y * 8 + 8;
            g_MagicEscapeTiles[idx].v[0] = &g_MagicEscapeGrid[y][x];
            g_MagicEscapeTiles[idx].v[1] = &g_MagicEscapeGrid[y][x + 1];
            g_MagicEscapeTiles[idx].v[2] = &g_MagicEscapeGrid[y + 1][x];
            g_MagicEscapeTiles[idx].v[3] = &g_MagicEscapeGrid[y + 1][x + 1];
            if (idx != 0) {
                CatPrim(&g_MagicEscapeTiles[idx - 1].poly[0], &g_MagicEscapeTiles[idx].poly[0]);
                CatPrim(&g_MagicEscapeTiles[idx - 1].poly[1], &g_MagicEscapeTiles[idx].poly[1]);
            }
            idx++;
        }
    }

    SetPolyF4(&g_MagicEscapeFadePoly[0]);
    setRGB0(&g_MagicEscapeFadePoly[0], 0, 0, 0);
    setXY4(&g_MagicEscapeFadePoly[0], 0, 0, 320, 0, 0, 166, 320, 166);

    SetPolyF4(&g_MagicEscapeFadePoly[1]);
    setRGB0(&g_MagicEscapeFadePoly[1], 0, 0, 0);
    setXY4(&g_MagicEscapeFadePoly[1], 0, 0, 320, 0, 0, 166, 320, 166);
}
