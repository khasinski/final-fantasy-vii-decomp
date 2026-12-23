//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ SVECTOR rot;
    /* 0x18 */ u8 pad18[0x28];
    /* 0x40 */ MATRIX mat;
} SnowCam;

typedef struct {
    /* 0x00 */ u8 pad00[0x24];
    /* 0x24 */ VECTOR pos;
} SnowPlayer;

extern SnowPlayer g_SnowPlayer;
extern VECTOR g_SnowCamPos;
extern MATRIX g_SnowCamMat;

void SnowUpdateCamLookAt(SnowCam* cam) {
    s32 dx;
    s32 dz;
    s32 dist;

    dx = (g_SnowPlayer.pos.vx >> 12) - g_SnowCamPos.vx;
    dz = (g_SnowPlayer.pos.vz >> 12) - g_SnowCamPos.vz;
    dist = SquareRoot0(dx * dx + dz * dz);

    cam->rot.vx = ratan2((g_SnowPlayer.pos.vy >> 12) - g_SnowCamPos.vy, dist);
    cam->rot.vy = -ratan2(dx, dz);
    cam->rot.vz = 0;

    RotMatrix(&cam->rot, &cam->mat);
    cam->mat.t[0] = 0;
    cam->mat.t[1] = 0x60;
    cam->mat.t[2] = 0;
    g_SnowCamMat = cam->mat;
}
