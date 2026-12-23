//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"
#include "retail_files.h"

// The files of the game. In the first release they lie in the folder of the field, and the discs in other languages
// have their own textures.
#ifdef RETAIL_JP
#define SUB_FILE(name, type) {LBA_FIELD_##name##_##type, SIZE_FIELD_##name##_##type}
#define SUB_LEVEL(number) LBA_FIELD_INITDAT##number##_BIN, SIZE_FIELD_INITDAT##number##_BIN
#else
#define SUB_FILE(name, type) {LBA_MINI_##name##_##type, SIZE_MINI_##name##_##type}
#define SUB_LEVEL(number) LBA_MINI_INITDAT##number##_BIN, SIZE_MINI_INITDAT##number##_BIN
#endif

SubFile g_SubMusicFiles[2] = {SUB_FILE(ASERI2, SND), SUB_FILE(SENSUI, SND)};
#if defined(RETAIL_JP)
SubFile g_SubTextTim = SUB_FILE(SEN011, TIZ);
SubFile g_SubGaugeTim = SUB_FILE(SEN003, TIZ);
#elif defined(RETAIL_PAL_FR)
SubFile g_SubTextTim = SUB_FILE(SEN013F, TIZ);
SubFile g_SubGaugeTim = SUB_FILE(SEN003F, TIZ);
#elif defined(RETAIL_PAL_DE)
SubFile g_SubTextTim = SUB_FILE(SEN013G, TIZ);
SubFile g_SubGaugeTim = SUB_FILE(SEN003G, TIZ);
#elif defined(SUB_SPANISH)
SubFile g_SubTextTim = SUB_FILE(SEN013S, TIZ);
SubFile g_SubGaugeTim = SUB_FILE(SEN003S, TIZ);
#else
SubFile g_SubTextTim = SUB_FILE(SEN013E, TIZ);
SubFile g_SubGaugeTim = SUB_FILE(SEN003E, TIZ);
#endif
s32 g_SubLevelFiles[SUB_MISSIONS * 2] = {
    SUB_LEVEL(0), SUB_LEVEL(1), SUB_LEVEL(2), SUB_LEVEL(3), SUB_LEVEL(4), SUB_LEVEL(5),
};

u8 g_SubMission = 0;
s16 g_SubResult = 0;
s32 g_SubEnd = 0;
#ifdef RETAIL_JP
s32 g_SubRunning = 1;
#endif
s32 g_SubPause = 0;
SubTimer g_SubTimer = {
    0, 0, 0, 0,   // start, last, now, delta
    0, 0, 0, 0,   // seconds, minutes, elapsed, left
    10 * 60 * 60, // limit: ten minutes for the battle
    15 * 60,      // endLeft: 15 seconds for the messages
};
s32 g_SubTimeBonus = 0;

s16 g_SubBuffer = 0;
s16 g_SubOtFar = SUB_OT_LENGTH - 1;
s16 g_SubOtNear = 0;
SubScreen g_SubScreen = {{SUB_CENTER_X, SUB_CENTER_X}, {SUB_SCREEN_H + SUB_CENTER_Y, SUB_CENTER_Y}, 0, 0};
MATRIX g_SubUnitMatrix = {{{4096, 0, 0}, {0, 4096, 0}, {0, 0, 4096}}, {0, 0, 0}}; // not used
MATRIX g_SubZeroMatrix = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0, 0}};
s32 g_SubFov = 128;
VECTOR g_SubAxisX = {-4096, 0, 0};
VECTOR g_SubAxisY = {0, -4096, 0};
VECTOR g_SubAxisZ = {0, 0, -4096};

u16 g_SubRepeatTimers[6] = {10, 10, 10, 10, 10};
u16 g_SubRepeatButtons[6] = {PADRup, PADRdown, PADRleft, PADR1, PADR2}; // five are used
u16 g_SubPadHeld = 0;
u16 g_SubPadLast = 0;
u16 g_SubPadPressed = 0;
u16 g_SubPadRepeated = 0;
u16 g_SubPad2Held = 0;
u16 g_SubPad2Last = 0;
u16 g_SubPad2Pressed = 0;
u16 g_SubPad2Repeated = 0;

s16 g_SubWindowX[2] = {-8, 8};
s16 g_SubWindowZ[2] = {-8, 8};

SubLight g_SubLight = {{0, 0, 0}, {0, 0, 0}};
CVECTOR g_SubLightColor = {255, 255, 255};
s32 g_SubLightFar = 896;
s32 g_SubLightMinCos = 1156;
