#ifndef RETAIL_SNOW_RUN_H
#define RETAIL_SNOW_RUN_H

#include "camera.h"
#include <libgpu.h>

// What the states of both games call to move and draw a run. The work areas are in the scratchpad.

// Draws the course as smooth snow or as a checkerboard. The first game has only the snow. The first release of the
// second one shows every trial on the checkerboard and passes a whole word, although the function takes a byte. In the
// later ones the player chooses between them for the trials, and the function looks for itself.
#ifndef SNOW_SECOND_COURSE
void SnowDrawCourse(u8 checkered, s32 behind, s16 count);
#define SNOW_DRAW_COURSE(behind, count) SnowDrawCourse(0, behind, count)
#elif defined(RETAIL_JP)
void SnowDrawCourse(s32 checkered, s32 behind, s32 count);
#define SNOW_DRAW_COURSE(behind, count) SnowDrawCourse(g_SnowTimeTrial, behind, count)
#else
void SnowDrawCourse(s32 behind, s32 count);
#define SNOW_DRAW_COURSE SnowDrawCourse
#endif
void SnowCalcSurfaceNormal(s32 segment, s32 poly, SVECTOR* normal, SnowWork* work);
void SnowDrawFadeToWhite(u32 level, u_long* ot);
void SnowDrawRider(SVECTOR* position, SnowWork* work, s32 update, s32 shadow);
void SnowDrawWake(SnowRider* rider, MATRIX* camera, SnowWork* work, s32 moving);
void SnowUpdateRiderPhysics(SnowRider* rider, SnowWork* work);
void SnowCalcRunScore(void);

// The states of the main loop, in their order.
void SnowMainFadeIn(void);
void SnowMainTitle(void);
void SnowMainRun(void);
void SnowMainGoal(void);
void SnowMainFinish(void);

// Where the rider is drawn: whole world units from g_SnowViewOrigin. An inline function would get the address in a
// register, which the original does not use.
#define SNOW_PLACE_RIDER(view)                                                                                         \
    (view).vx = (g_SnowRider.position.vx >> 12) - g_SnowViewOrigin.x;                                                  \
    (view).vy = (g_SnowRider.position.vy >> 12) - g_SnowViewOrigin.y;                                                  \
    (view).vz = (g_SnowRider.position.vz >> 12) - g_SnowViewOrigin.z

extern RECT g_SnowScreens; // both frame buffers
extern SVECTOR g_SnowTitleView;
extern SVECTOR g_SnowRunView;

// The slope of the ground, or level in the air. Only the shadow takes it, and loses it: see SnowDrawPlayerShadow.
static inline void SnowUpdateTargetTilt(s32 airborneTicks) {
    if (airborneTicks > 8) {
        g_SnowRider.targetTilt.vz = 0;
        g_SnowRider.targetTilt.vx = 0;
    } else {
        SnowNormalToAngles(&g_SnowRider.normal, &g_SnowRider.targetTilt);
    }
}

#endif
