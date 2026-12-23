//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"
#include <libetc.h>

// How the tilt of the camera and the roll follow the 33 steps of a turn.
extern s16 g_SubTiltX[33];
extern s16 g_SubTiltY[33];
extern s16 g_SubTiltZ[33];
extern s16 g_SubRoll[33];

#define SUB_MAX_PITCH 0x200
#define SUB_TURN_STEPS 16

// Steers the submarine with the pad: speed, torpedoes, depth, direction and camera.
void SubControlPlayer(void) {
    u16 pad;
    s32 level;
    s32 y;
    s32 camera;
    s16 rx;
    s16 ry;
    s16 hx;
    s16 hy;
    s16 my;
    s16 tx;
    s16 ty;
    s16 tz;

    pad = g_SubPadRepeated;
    level = g_SubPlayer.speedLevel;
    if (pad & PADRup) {
        level++;
    }
    if (pad & PADRdown) {
        level--;
    }
    if (level > 17) {
        level = 17;
    }
    if (level <= 0) {
        level = 1;
    }
    g_SubPlayer.speedLevel = level;
    g_SubPlayer.speed = g_SubSpeeds[level];
    if (pad & PADRleft) {
        SubFireTorpedo();
    }

    pad = g_SubPadHeld;
    level = g_SubPlayer.speedLevel;
    if ((pad & PADRup) && level == 17) {
        level = 18;
    }
    if ((pad & PADRdown) && level == 1) {
        level = 0;
    }
    g_SubPlayer.speedLevel = level;
    g_SubPlayer.speed = g_SubSpeeds[level];

#ifndef RETAIL_JP
    // Without a turn of the player it turns away from what is ahead.
    if (pad & PADLright) {
        g_SubPlayer.lastTurn = SUB_TURN_RIGHT;
    } else if (pad & PADLleft) {
        g_SubPlayer.lastTurn = SUB_TURN_LEFT;
    } else if (g_SubPlayer.alerts & SUB_ALERT_AHEAD) {
        if (g_SubPlayer.turnsBack == 0) {
            g_SubPlayer.turnsBack = 1;
            if ((g_SubPlayer.alerts & (SUB_ALERT_LEFT | SUB_ALERT_RIGHT)) == SUB_ALERT_LEFT) {
                pad |= PADLright;
                g_SubPlayer.lastTurn = SUB_TURN_RIGHT;
            } else if ((g_SubPlayer.alerts & (SUB_ALERT_LEFT | SUB_ALERT_RIGHT)) == SUB_ALERT_RIGHT) {
                pad |= PADLleft;
                g_SubPlayer.lastTurn = SUB_TURN_LEFT;
            } else if (g_SubPlayer.lastTurn == SUB_TURN_RIGHT) {
                pad |= PADLright;
            } else if (g_SubPlayer.lastTurn == SUB_TURN_LEFT) {
                pad |= PADLleft;
            }
        } else {
            if (g_SubPlayer.lastTurn == SUB_TURN_RIGHT) {
                pad |= PADLright;
            } else if (g_SubPlayer.lastTurn == SUB_TURN_LEFT) {
                pad |= PADLleft;
            }
        }
    } else {
        g_SubPlayer.turnsBack = 0;
    }
#endif

    y = g_SubPlayer.pos.vy;
    if (pad & PADL1) {
        y -= 0x1000;
    }
    if (pad & PADL2) {
        y += 0x1000;
    }
    if (y < g_SubMinDepth) {
        y = g_SubMinDepth;
    }
    if (y > 0x400000) {
        y = 0x400000;
    }
    if (y < g_SubMapCells[g_SubPlayer.cell].floorY << 12) {
        g_SubPlayer.pos.vy = y;
    }

    rx = g_SubPlayer.rot.vx;
    ry = g_SubPlayer.rot.vy;
    if (pad & PADLup) {
        rx -= 16;
    }
    if (pad & PADLdown) {
        rx += 16;
    }
    if (pad & PADLright) {
        ry += 32;
    }
    if (pad & PADLleft) {
        ry -= 32;
    }
    if (rx > SUB_MAX_PITCH) {
        rx = SUB_MAX_PITCH;
    }
    if (rx < -SUB_MAX_PITCH) {
        rx = -SUB_MAX_PITCH;
    }
    if (ry > 0x800) {
        ry -= 0x1000;
    }
    if (ry < -0x800) {
        ry += 0x1000;
    }
    g_SubPlayer.rot.vx = rx;
    g_SubPlayer.rot.vy = ry;

    hx = g_SubPlayer.heading.vx;
    hy = g_SubPlayer.heading.vy;
    if (pad & PADLup) {
        hx -= 16;
    }
    if (pad & PADLdown) {
        hx += 16;
    }
    if (pad & PADLright) {
        hy += 32;
    }
    if (pad & PADLleft) {
        hy -= 32;
    }
    if (hx > SUB_MAX_PITCH) {
        hx = SUB_MAX_PITCH;
    }
    if (hx < -SUB_MAX_PITCH) {
        hx = -SUB_MAX_PITCH;
    }
    if (hy > 0x800) {
        hy -= 0x1000;
    }
    if (hy < -0x800) {
        hy += 0x1000;
    }
    g_SubPlayer.heading.vx = hx;
    g_SubPlayer.heading.vy = hy;

    my = g_SubPlayer.moveRot.vy;
    if (pad & PADLright) {
        my += 32;
    }
    if (pad & PADLleft) {
        my -= 32;
    }
    if (my > 0x800) {
        my -= 0x1000;
    }
    if (my < -0x800) {
        my += 0x1000;
    }
    g_SubPlayer.moveRot.vy = my;

    tx = g_SubPlayer.turn.vx;
    ty = g_SubPlayer.turn.vy;
    tz = g_SubPlayer.turn.vz;
    if (g_SubPlayer.camMode == 0 || g_SubPlayer.speedLevel == 9) {
        pad &= 0xFFF;
    }
    if (pad & PADLup) {
        tx++;
    } else if (pad & PADLdown) {
        tx--;
    } else {
        if (tx > 0) {
            tx--;
        }
        if (tx < 0) {
            tx++;
        }
    }
    if (pad & PADLright) {
        ty--;
        tz++;
    } else if (pad & PADLleft) {
        ty++;
        tz--;
    } else {
        if (ty > 0) {
            ty--;
        }
        if (ty < 0) {
            ty++;
        }
        if (tz > 0) {
            tz--;
        }
        if (tz < 0) {
            tz++;
        }
    }
    if (tx < -SUB_TURN_STEPS) {
        tx = -SUB_TURN_STEPS;
    }
    if (ty < -SUB_TURN_STEPS) {
        ty = -SUB_TURN_STEPS;
    }
    if (tz < -SUB_TURN_STEPS) {
        tz = -SUB_TURN_STEPS;
    }
    if (tx > SUB_TURN_STEPS) {
        tx = SUB_TURN_STEPS;
    }
    if (ty > SUB_TURN_STEPS) {
        ty = SUB_TURN_STEPS;
    }
    if (tz > SUB_TURN_STEPS) {
        tz = SUB_TURN_STEPS;
    }
    g_SubPlayer.turn.vx = tx;
    g_SubPlayer.turn.vy = ty;
    g_SubPlayer.turn.vz = tz;
    g_SubPlayer.camTilt.vx = g_SubTiltX[tx + SUB_TURN_STEPS];
    g_SubPlayer.camTilt.vy = g_SubTiltY[ty + SUB_TURN_STEPS];
    g_SubPlayer.camTilt.vz = g_SubTiltZ[tz + SUB_TURN_STEPS];
    g_SubPlayer.rot.vz = g_SubRoll[tz + SUB_TURN_STEPS];

    pad = g_SubPadPressed;
    camera = g_SubPlayer.camera;
    if (pad & PADR2) {
        camera++;
        if (camera >= 4) {
            camera = 0;
        }
        SubStartCameraPreset(camera);
        g_SubCamInterp.active = 1;
        g_SubPlayer.camera = camera;
    } else if (pad & PADR1) {
        g_SubPlayer.farCamera ^= 1;
        if (g_SubPlayer.farCamera == 1) {
            camera = 4;
        }
        SubStartCameraPreset(camera);
        g_SubCamInterp.active = 1;
    }
    if (g_SubCamInterp.active) {
        SubStepCamera();
    }
}
