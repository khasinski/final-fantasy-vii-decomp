//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"

// How the tilt of the camera and the roll follow the 33 steps of a turn.
extern s16 g_SubTiltX[33];
extern s16 g_SubTiltY[33];
extern s16 g_SubTiltZ[33];
extern s16 g_SubRoll[33];

#ifdef RETAIL_JP
#define SUB_MAX_PITCH 0x3F0
#define SUB_PITCH_STEP 4
#define SUB_YAW_STEP 8
#else
#define SUB_MAX_PITCH 0x200
#define SUB_PITCH_STEP 16
#define SUB_YAW_STEP 32
#endif
#define SUB_TURN_STEPS 16

// Steers the submarine with the pad: speed, torpedoes, depth, direction and camera.
void SubControlPlayer(void) {
    u16 pad;
    s32 level;
    s32 heldLevel;
    s32 y;
    s32 camera;
    s16 rx;
    s16 ry;
    s16 hx;
    s16 hy;
    s16 my;
#ifdef RETAIL_JP
    s16 rz;
    s16 hz;
    s16 mx;
    s16 mz;
#endif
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
    if (level > SUB_SPEEDS - 2) {
        level = SUB_SPEEDS - 2;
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
    heldLevel = g_SubPlayer.speedLevel;
    if ((pad & PADRup) && heldLevel == SUB_SPEEDS - 2) {
        heldLevel = SUB_SPEEDS - 1;
    }
    if ((pad & PADRdown) && heldLevel == 1) {
        heldLevel = 0;
    }
    g_SubPlayer.speedLevel = heldLevel;
    g_SubPlayer.speed = g_SubSpeeds[heldLevel];

#ifndef RETAIL_JP
    // Without a turn of the player it turns away from what is ahead.
    if (pad & PADLright) {
        g_SubPlayer.lastTurn = SUB_TURN_RIGHT;
    } else if (pad & PADLleft) {
        g_SubPlayer.lastTurn = SUB_TURN_LEFT;
    } else if (g_SubPlayer.alerts & SUB_ALERT_AHEAD) {
        if (g_SubPlayer.turnsAway == 0) {
            g_SubPlayer.turnsAway = 1;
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
        g_SubPlayer.turnsAway = 0;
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
    if (y > SUB_SEA_DEPTH << 12) {
        y = SUB_SEA_DEPTH << 12;
    }
    if (y < g_SubMapCells[g_SubPlayer.cell].floorY << 12) {
        g_SubPlayer.pos.vy = y;
    }

    rx = g_SubPlayer.rot.vx;
    ry = g_SubPlayer.rot.vy;
#ifdef RETAIL_JP
    rz = g_SubPlayer.rot.vz;
#endif
    if (pad & PADLup) {
        rx -= SUB_PITCH_STEP;
    }
    if (pad & PADLdown) {
        rx += SUB_PITCH_STEP;
    }
    if (pad & PADLright) {
        ry += SUB_YAW_STEP;
    }
    if (pad & PADLleft) {
        ry -= SUB_YAW_STEP;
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
#ifdef RETAIL_JP
    g_SubPlayer.rot.vz = rz;
#endif

    hx = g_SubPlayer.heading.vx;
    hy = g_SubPlayer.heading.vy;
#ifdef RETAIL_JP
    hz = g_SubPlayer.heading.vz;
#endif
    if (pad & PADLup) {
        hx -= SUB_PITCH_STEP;
    }
    if (pad & PADLdown) {
        hx += SUB_PITCH_STEP;
    }
    if (pad & PADLright) {
        hy += SUB_YAW_STEP;
    }
    if (pad & PADLleft) {
        hy -= SUB_YAW_STEP;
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
#ifdef RETAIL_JP
    g_SubPlayer.heading.vz = hz;
#endif

#ifdef RETAIL_JP
    mx = g_SubPlayer.moveRot.vx;
#endif
    my = g_SubPlayer.moveRot.vy;
#ifdef RETAIL_JP
    mz = g_SubPlayer.moveRot.vz;
#endif
    if (pad & PADLright) {
        my += SUB_YAW_STEP;
    }
    if (pad & PADLleft) {
        my -= SUB_YAW_STEP;
    }
    if (my > 0x800) {
        my -= 0x1000;
    }
    if (my < -0x800) {
        my += 0x1000;
    }
#ifdef RETAIL_JP
    g_SubPlayer.moveRot.vx = mx;
#endif
    g_SubPlayer.moveRot.vy = my;
#ifdef RETAIL_JP
    g_SubPlayer.moveRot.vz = mz;
#endif

    tx = g_SubPlayer.turn.vx;
    ty = g_SubPlayer.turn.vy;
    tz = g_SubPlayer.turn.vz;
    if (g_SubPlayer.camMode == 0 || g_SubPlayer.speedLevel == SUB_SPEED_STOP) {
        pad &= ~(PADLup | PADLdown | PADLleft | PADLright);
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
