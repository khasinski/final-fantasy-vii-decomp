//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define TILT_ON 0x80
#define TILT_DELAY 15
#define TILT_STEP 5
#define TILT_MAX 350

extern s32 g_WorldTiltInput; // set again in every frame
extern s32 g_WorldTiltOn;
extern s32 g_WorldTiltMoving;
extern s32 g_WorldTiltWasOn;
extern s32 g_WorldTiltAverage;
extern s32 g_WorldTiltDelay;
extern s32 g_WorldTiltFrames;
extern s32 g_WorldCameraTilt;

// Tilts the camera when the input has been on for a while, and back when it is off
void WorldCameraUpdateTilt(void) {
    if (g_WorldState == WORLD_STATE_RUNNING && g_WorldMapId != WORLD_MAP_UNDERWATER) {
        g_WorldTiltAverage = (g_WorldTiltAverage * 7 + (g_WorldTiltInput << 8)) >> 3;
        g_WorldTiltOn = g_WorldTiltAverage > TILT_ON;
        g_WorldTiltFrames = g_WorldTiltOn ? g_WorldTiltFrames + 1 : 0;
        if (g_WorldTiltWasOn != g_WorldTiltOn) {
            g_WorldTiltMoving = 0;
            g_WorldTiltDelay = TILT_DELAY;
        }
        if (WmIsPcEntityMoving() || g_WorldTiltFrames >= TILT_DELAY) {
            if (g_WorldTiltDelay-- < 0) {
                g_WorldTiltMoving = 1;
            }
        }
        if (g_WorldTiltMoving) {
            if (g_WorldTiltOn) {
                if (g_WorldCameraTilt > -TILT_MAX) {
                    g_WorldCameraTilt -= TILT_STEP;
                }
            } else if (g_WorldCameraTilt < 0) {
                g_WorldCameraTilt += TILT_STEP;
            }
        }
        g_WorldTiltWasOn = g_WorldTiltOn;
    }
}
