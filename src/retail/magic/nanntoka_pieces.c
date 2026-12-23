//! PSYQ=3.3 CC1=2.6.3
#include "nanntoka.h"

// Lays the pieces out as the picture they come from, and lets the outer ones fly faster.
void MagicInitPieces(void) {
    long offsetX;
    long offsetY;
    s32 depth;
    s32 x;
    s32 y;
    s32 i;
    s32 j;
    s32 n;

    x = GetTPage(2, 0, 0x300, 0) << 16;
    depth = ReadGeomScreen() * 4;
    ReadGeomOffset(&offsetX, &offsetY);
    for (i = 0; i < PIECE_ROWS; i++) {
        for (j = 0; j < PIECE_COLUMNS; j++) {
            g_MagicPieces[i][j].pos.vz = depth;
            g_MagicPieces[i][j].pos.vx = j * 8 - (s16)(offsetX - 4);
            g_MagicPieces[i][j].pos.vy = i * 8 - (s16)(offsetY - 4);
            g_MagicPieces[i][j].pos.pad = rand() % PIECE_TURNS;
            y = rand();
            g_MagicPieces[i][j].speed.vy = (i - 24) * 2 - (y & 3);
            g_MagicPieces[i][j].speed.vx = (j - 20) * 2 - ((j - 20) >> 1);
            y %= 5;
            n = (32 - i) * 2;
            g_MagicPieces[i][j].speed.vz = -(n * y);
            g_MagicPieces[i][j].textureLeft = (i << 11) | (j * 8);
            g_MagicPieces[i][j].textureRight = (g_MagicPieces[i][j].textureLeft + 8) | x;
        }
    }
    // The right quarter of the picture lies below the rest of it.
    for (i = 0, y = 21; i < 7; i++, y++) {
        for (j = 30, x = 0; j < PIECE_COLUMNS; j++, x++) {
            g_MagicPieces[i][j].textureLeft = (y << 11) | (x << 3);
            g_MagicPieces[i][j].textureRight &= 0xFFFF0000;
            g_MagicPieces[i][j].textureRight |= g_MagicPieces[i][j].textureLeft + 8;
        }
    }
    for (i = 7, y = 21; i < 14; i++, y++) {
        for (j = 30, x = 10; j < PIECE_COLUMNS; j++, x++) {
            g_MagicPieces[i][j].textureLeft = (y << 11) | (x << 3);
            g_MagicPieces[i][j].textureRight &= 0xFFFF0000;
            g_MagicPieces[i][j].textureRight |= g_MagicPieces[i][j].textureLeft + 8;
        }
    }
    for (i = 14, y = 21; i < PIECE_ROWS; i++, y++) {
        for (j = 30, x = 20; j < PIECE_COLUMNS; j++, x++) {
            g_MagicPieces[i][j].textureLeft = (y << 11) | (x << 3);
            g_MagicPieces[i][j].textureRight &= 0xFFFF0000;
            g_MagicPieces[i][j].textureRight |= g_MagicPieces[i][j].textureLeft + 8;
        }
    }
    for (i = 0; i < PIECE_TURNS; i++) {
        g_MagicPieceAngles[i].vx = g_MagicPieceAngles[i].vy = g_MagicPieceAngles[i].vz = 0;
        n = i * 48 + 72;
        g_MagicPieceTurns[i].vx = rand() % (n * 2) - n;
        g_MagicPieceTurns[i].vy = rand() % (n * 2) - n;
        g_MagicPieceTurns[i].vz = rand() % (n * 2) - n;
    }
}

// Every piece moves on its own and turns like all others of its kind.
void MagicAddPieces(MagicSceneWork* work) {
    POLY_FT4* poly;
    s32 n;
    SVECTOR* angle;
    s32 i;
    s32 j;

    work->vertices[0].vx = -16;
    work->vertices[0].vy = -16;
    work->vertices[0].vz = 0;
    work->vertices[1].vx = 16;
    work->vertices[1].vy = -16;
    work->vertices[1].vz = 0;
    work->vertices[2].vx = -16;
    work->vertices[2].vy = 16;
    work->vertices[2].vz = 0;
    work->vertices[3].vx = 16;
    work->vertices[3].vy = 16;
    work->vertices[3].vz = 0;
    for (i = 0; i < PIECE_TURNS; i++) {
        // In one step the compiler would keep the pointer for the updates below.
        angle = g_MagicPieceAngles;
        angle += i;
        RotMatrix(angle, &work->turns[i]);
        if (!g_BattlePaused) {
            g_MagicPieceAngles[i].vx += g_MagicPieceTurns[i].vx;
            g_MagicPieceAngles[i].vy += g_MagicPieceTurns[i].vy;
            g_MagicPieceAngles[i].vz += g_MagicPieceTurns[i].vz;
        }
    }
    poly = g_MagicPrimBuffer;
    for (i = 0; i < PIECE_ROWS; i++) {
        for (j = 0; j < PIECE_COLUMNS; j++) {
            work->matrix.t[0] = g_MagicPieces[i][j].pos.vx * 4;
            work->matrix.t[1] = g_MagicPieces[i][j].pos.vy * 4;
            work->matrix.t[2] = g_MagicPieces[i][j].pos.vz;
            gte_SetRotMatrix(&work->turns[g_MagicPieces[i][j].pos.pad]);
            gte_SetTransMatrix(&work->matrix);
            gte_ldv3(&work->vertices[0], &work->vertices[1], &work->vertices[2]);
            gte_rtpt();
            if (!g_BattlePaused) {
                n = g_MagicPieces[i][j].speed.vz;
                g_MagicPieces[i][j].pos.vx += g_MagicPieces[i][j].speed.vx;
                g_MagicPieces[i][j].pos.vz += n;
                g_MagicPieces[i][j].pos.vy += g_MagicPieces[i][j].speed.vy;
                g_MagicPieces[i][j].speed.vy += 5;
                n -= n >> 4;
                g_MagicPieces[i][j].speed.vz = n;
            }
            gte_stflg(&work->flag);
            if (!(work->flag & 0x60000)) {
                gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
                gte_ldv0(&work->vertices[3]);
                gte_rtps();
                n = g_MagicPieces[i][j].textureLeft;
                *(u32*)&poly->r0 = 0x808080;
                *(u32*)&poly->u0 = n;
                *(u32*)&poly->u1 = g_MagicPieces[i][j].textureRight;
                *(u32*)&poly->u2 = n + 0x800;
                *(u32*)&poly->u3 = n + 0x808;
                gte_stsxy(&poly->x3);
                setlen(poly, 9);
                setcode(poly, 0x2C);
                addPrim(&g_cDb->ot[4], poly);
                poly++;
            }
        }
    }
    g_MagicPrimBuffer = poly;
}
