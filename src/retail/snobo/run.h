#ifndef RETAIL_SNOW_RUN_H
#define RETAIL_SNOW_RUN_H

#include "camera.h"

// What the states of both games call to move and draw a run. The work areas are in the scratchpad.

// Draws the course as smooth snow or as a checkerboard. The first course has only the snow. The first release of the
// second one shows every trial on the checkerboard and passes a whole word, although the function takes a byte. In the
// later ones the player chooses between them, and the function looks for itself.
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
void SnowCalcSurfaceNormal(s32 segment, s32 poly, SVECTOR* normal, void* work);
void SnowDrawFadeToWhite(u32 level, u_long* ot);
void SnowDrawRider(SVECTOR* position, void* work, s32 update, s32 shadow);
void SnowDrawWake(SnowRider* rider, MATRIX* camera, void* work, s32 moving);
void SnowUpdateRiderPhysics(SnowRider* rider, void* work);
void SnowCalcRunScore(void);

// The states of the main loop, in their order.
void SnowMainFadeIn(void);
void SnowMainTitle(void);
void SnowMainRun(void);
void SnowMainGoal(void);
void SnowMainFinish(void);

// The rider seen from the camera.
extern SVECTOR g_SnowTitleView;
extern SVECTOR g_SnowRunView;

#endif
