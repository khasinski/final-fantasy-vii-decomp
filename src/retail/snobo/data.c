//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "camera.h"
#include "system.h"
#include "retail_files.h"
#ifdef SNOW_SECOND_COURSE
#include "../snobo2/ghost.h"
#endif

// The settings of the snowboard games: files, screens, courses and sound.
// No known code uses the zero word between g_SnowDispEnv and g_SnowCourseFirstSec, which is not defined here
// (0x800BFE6C in SNOBO and 0x800B8358 in SNOBO2 of the American version).

// The files are in the field folder of the first release. The European ones have a texture file for every language.
#define SNOW_DISC_FILE_IN(folder, name) {LBA_##folder##_##name##_LZS, SIZE_##folder##_##name##_LZS}
#ifdef RETAIL_JP
#define SNOW_DISC_FILE(name) SNOW_DISC_FILE_IN(FIELD, name)
#else
#define SNOW_DISC_FILE(name) SNOW_DISC_FILE_IN(MINI, name)
#endif
#if defined(RETAIL_PAL_FR)
#define SNOW_TEXTURES(tim) SNOW_DISC_FILE(tim##FR)
#elif defined(RETAIL_PAL_DE)
#define SNOW_TEXTURES(tim) SNOW_DISC_FILE(tim##GM)
#elif defined(SNOW_SPANISH)
#define SNOW_TEXTURES(tim) SNOW_DISC_FILE(tim##SP)
#else
#define SNOW_TEXTURES(tim) SNOW_DISC_FILE(tim)
#endif

#ifdef SNOW_SECOND_COURSE
SnowFile g_SnowSoundFile = SNOW_DISC_FILE(BGM2);
SnowFile g_SnowTextureFile = SNOW_TEXTURES(TIM2);
SnowFile g_SnowModelFile = SNOW_DISC_FILE(TMD2);
#else
SnowFile g_SnowSoundFile = SNOW_DISC_FILE(BGM);
SnowFile g_SnowTextureFile = SNOW_TEXTURES(TIM);
SnowFile g_SnowModelFile = SNOW_DISC_FILE(TMD);
#endif

// Two buffers, one above the other. Each is drawn while the other one is on the screen.
#ifdef SNOW_PAL
#define SNOW_SCREEN_Y 24
#else
#define SNOW_SCREEN_Y 0
#endif
#define SNOW_DRAW_ENV(y) {{0, y, 320, 240}, {160, (y) + 120}, {0, 0, 0, 0}, 0, 1, 0, 1, 255, 255, 255, {0}}
#define SNOW_DISP_ENV(y) {{0, y, 320, 240}, {0, SNOW_SCREEN_Y, 256, 240}, 0, 0, 0, 0}
DRAWENV g_SnowDrawEnv[2] = {SNOW_DRAW_ENV(0), SNOW_DRAW_ENV(240)};
DISPENV g_SnowDispEnv[2] = {SNOW_DISP_ENV(240), SNOW_DISP_ENV(0)};

// How the camera moves in a run, see SnowUpdateCamera. The second course asks for its own mode and leaves this unused.
#if defined(SNOW_PAL) && !defined(SNOW_SECOND_COURSE)
u16 g_SnowSpeedDigits = 0;
#endif
s16 g_SnowUnusedMode = 0; // no code uses this halfword
s16 g_SnowCameraMode = 0;

// The first segment of every course and the one with the goal, counted through all the courses.
#ifdef SNOW_SECOND_COURSE
s16 g_SnowCourseFirstSec[6] = {0, 8, 206, 215, 421, 0};
s16 g_SnowCourseGoalSec[8] = {300, 350, 500, 400, 450, 550, 600}; // left from the first game
#else
s16 g_SnowCourseFirstSec[8] = {0, 301, 451, 351, 401, 501, 551};
s16 g_SnowCourseGoalSec[8] = {300, 350, 500, 400, 450, 550, 600};
#endif

// Where the pieces of music are in the sound file.
#ifdef SNOW_SECOND_COURSE
s32 g_SnowBgmOffset = 0;
s32 g_SnowAmbienceOffset = 0x1C;
s32 g_SnowGoalMusicOffset = 0x10A4;
#endif

// How the camera sits behind the rider. The game changes the first one.
SnowCamRig g_SnowCamPreset = {{64, 2048, 0, 0}, {0, 128, 320, 0}};
SnowCamRig g_SnowDefaultCamPreset = {{64, 2048, 0, 0}, {0, 128, 320, 0}};

#ifdef SNOW_SECOND_COURSE
#ifdef RETAIL_JP
#define SNOW_GHOST(number) {0, 0, 0, 0, (SnowGhostFrame*)(0x80100000 + (number) * 0x20000)}
SnowGhost g_SnowGhosts[4] = {SNOW_GHOST(0), SNOW_GHOST(1), SNOW_GHOST(2), SNOW_GHOST(3)};
s16 g_SnowGhostStyle = 0;
#else
#define SNOW_GHOST(number, digit) \
    {0, 0, 0, 0, (SnowGhostFrame*)(0x80110000 + (number) * 0x1A000), \
     {{digit, digit, digit, digit, digit, digit, digit, digit}}}
SnowGhost g_SnowGhosts[4] = {SNOW_GHOST(0, 0), SNOW_GHOST(1, 9), SNOW_GHOST(2, 9), SNOW_GHOST(3, 9)};
s16 g_SnowGhostStyle = 1;
#endif
#else
s32 g_SnowBgmOffset = 0;
s32 g_SnowAmbienceOffset = 0x1C;
#endif

RECT g_SnowScreens = {0, 0, 320, 480};

#ifndef SNOW_SECOND_COURSE
u8 g_SnowCourseLocations[8] = {0, 0, 0, 2, 1, 4, 8}; // for the field, where the ride ends
#endif

// Where the pictures are in the texture file.
s32 g_SnowTextureOffsets[SNOW_TEXTURE_COUNT] = {
#ifndef SNOW_SECOND_COURSE
    0, 4160, 5376, 11968, 12544, 16704,
#if defined(RETAIL_PAL_FR)
    18352,
#elif defined(RETAIL_PAL_DE)
    18496,
#elif defined(SNOW_SPANISH)
    18468,
#else
    18368,
#endif
#elif defined(RETAIL_JP)
    0, 4160, 5376, 5952, 10112, 14272, 18432, 22592, 26752, 27264, 27384, 31544, 38136, 54584, 83648, 90672,
#else
    0, 4160, 5376, 9536, 10112, 14272, 18432, 22592, 26752, 30912, 31424, 31544, 35704, 42296, 45496,
#if defined(RETAIL_PAL_FR)
    50168, 53224, 57656, 76152,
#elif defined(RETAIL_PAL_DE)
    49976, 53032, 57496, 75992,
#elif defined(SNOW_SPANISH)
    50168, 53292, 57836, 76332,
#elif defined(RETAIL_JP_INT)
    74560, 81584,
#else
    74560, 81584, 100080,
#endif
#endif
};
