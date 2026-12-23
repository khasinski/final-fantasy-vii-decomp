//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"
#include "retail_files.h"

#define PAD_R2 0x0002
#define PAD_R1 0x0008
#define PAD_TRIANGLE 0x0010
#define PAD_CROSS 0x0040
#define PAD_SQUARE 0x0080

// The files of the game. In the first release they lie in the folder of the field, and the discs in other languages
// have their own textures.
#ifdef RETAIL_JP
#define SUB_FILE(name, type) {LBA_FIELD_##name##_##type, SIZE_FIELD_##name##_##type}
#define SUB_LEVEL(number) LBA_FIELD_INITDAT##number##_BIN, SIZE_FIELD_INITDAT##number##_BIN
#else
#define SUB_FILE(name, type) {LBA_MINI_##name##_##type, SIZE_MINI_##name##_##type}
#define SUB_LEVEL(number) LBA_MINI_INITDAT##number##_BIN, SIZE_MINI_INITDAT##number##_BIN
#endif

SubFile g_SubSoundFiles[2] = {SUB_FILE(ASERI2, SND), SUB_FILE(SENSUI, SND)};
#if defined(RETAIL_JP)
SubFile g_SubTextTim = SUB_FILE(SEN011, TIZ);
SubFile g_SubGaugeTim = SUB_FILE(SEN003, TIZ);
#elif defined(RETAIL_PAL_FR)
SubFile g_SubTextTim = SUB_FILE(SEN013F, TIZ);
SubFile g_SubGaugeTim = SUB_FILE(SEN003F, TIZ);
#elif defined(RETAIL_PAL_DE)
SubFile g_SubTextTim = SUB_FILE(SEN013G, TIZ);
SubFile g_SubGaugeTim = SUB_FILE(SEN003G, TIZ);
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
SubFile g_SubTextTim = SUB_FILE(SEN013S, TIZ);
SubFile g_SubGaugeTim = SUB_FILE(SEN003S, TIZ);
#else
SubFile g_SubTextTim = SUB_FILE(SEN013E, TIZ);
SubFile g_SubGaugeTim = SUB_FILE(SEN003E, TIZ);
#endif
s32 g_SubLevelFiles[6 * 2] = {
    SUB_LEVEL(0), SUB_LEVEL(1), SUB_LEVEL(2), SUB_LEVEL(3), SUB_LEVEL(4), SUB_LEVEL(5),
};

u8 g_SubMission = 0;
s16 g_SubResult = 0;
s32 g_SubEnd = 0;
#ifdef RETAIL_JP
s32 g_SubRunning = 1;
#endif
s32 g_SubPause = 0;
// Ten minutes for the battle and 15 seconds for the messages.
SubTimer g_SubTimer = {0, 0, 0, 0, 0, 0, 0, 0, 10 * 60 * 60, 15 * 60};
s32 g_SubTimeBonus = 0;

s16 g_SubBuffer = 0;
s16 g_SubOtFar = SUB_OT_LENGTH - 1;
s16 g_SubOtNear = 0;
SubScreen g_SubScreen = {{160, 160}, {240 + 150, 150}, 0, 0};
MATRIX g_SubUnitMatrix = {{{4096, 0, 0}, {0, 4096, 0}, {0, 0, 4096}}, {0, 0, 0}}; // not used
MATRIX g_SubZeroMatrix = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0, 0}};
s32 g_SubFov = 128;
VECTOR g_SubAxisX = {-4096, 0, 0};
VECTOR g_SubAxisY = {0, -4096, 0};
VECTOR g_SubAxisZ = {0, 0, -4096};

u16 g_SubRepeatTimers[6] = {10, 10, 10, 10, 10};
u16 g_SubRepeatButtons[6] = {PAD_TRIANGLE, PAD_CROSS, PAD_SQUARE, PAD_R1, PAD_R2}; // five are used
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

SVECTOR g_SubLightPos = {0, 0, 0};
SVECTOR g_SubLightDir = {0, 0, 0};
CVECTOR g_SubLightColor = {255, 255, 255};
s32 g_SubLightFar = 896;
s32 g_SubLightMinCos = 1156;
