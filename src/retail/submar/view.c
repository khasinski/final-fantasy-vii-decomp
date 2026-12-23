//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"
#include "gte.h"

typedef struct {
    /* 0x0 */ SVECTOR rot;
    /* 0x8 */ VECTOR pos;
} ViewWork;

#define VIEW_WORK ((ViewWork*)0x1F800000)

// Makes the matrix of the camera from the place of the submarine and leaves its shift in the GTE.
void SubUpdateView(void) {
    VIEW_WORK->rot.vx = -g_SubPlayer.camRot.vx - g_SubPlayer.camTilt.vx;
    if (!g_SubPlayer.camFixed) {
        VIEW_WORK->rot.vx -= g_SubPlayer.heading.vx;
    }
    VIEW_WORK->rot.vy = -g_SubPlayer.heading.vy - g_SubPlayer.camRot.vy - g_SubPlayer.camTilt.vy;
    VIEW_WORK->rot.vz = -g_SubPlayer.heading.vz - g_SubPlayer.camRot.vz - g_SubPlayer.camTilt.vz;
    SubRotMatrix(&VIEW_WORK->rot, &g_SubViewMatrix);

    VIEW_WORK->pos.vx = g_SubPlayer.pos.vx >> 12;
    VIEW_WORK->pos.vy = g_SubPlayer.pos.vy >> 12;
    VIEW_WORK->pos.vz = g_SubPlayer.pos.vz >> 12;
    gte_SetRotMatrix(&g_SubViewMatrix);
    gte_ldlvl(&VIEW_WORK->pos);
    gte_rtir();
    gte_stlvnl(&VIEW_WORK->pos);
    g_SubViewMatrix.t[0] = -VIEW_WORK->pos.vx;
    g_SubViewMatrix.t[1] = -VIEW_WORK->pos.vy;
    g_SubViewMatrix.t[2] = -VIEW_WORK->pos.vz + g_SubPlayer.camDist;
    gte_SetTransMatrix(&g_SubViewMatrix);
}
