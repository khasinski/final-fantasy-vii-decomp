//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect garyu, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has garyu_data_jp.c
#include "../magic/effect_data.h"

#define FLASH_FRAMES 4
#define ROCK_KINDS 3
typedef struct MagicSwayWork MagicSwayWork; // of garyu_tornado.c
typedef struct MagicTornadoWork MagicTornadoWork; // of garyu_tornado.c

extern s32 g_GaryuRockModel1[];
extern s32 g_GaryuRockModel2[];
extern s32 g_GaryuRockModel3[];
extern SpriteAnim g_GaryuSmokeAnim;

s32* g_MagicRockModels[ROCK_KINDS] = {g_GaryuRockModel1, g_GaryuRockModel2, g_GaryuRockModel3};
s32 g_MagicTornadoPage = 0;
MagicTornadoWork* g_MagicTornadoWork = (MagicTornadoWork*)getScratchAddr(0);
SVECTOR g_MagicSway = {0, 0, 0};
SVECTOR g_MagicSwaySpeed = {0, 0, 0};
MagicSwayWork* g_MagicSwayWork = (MagicSwayWork*)getScratchAddr(0);
// not used
void* g_MagicUnusedWork = (void*)getScratchAddr(0);
MATRIX g_MagicTornadoMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
SpriteRenderDesc g_MagicSmokeSprite = {&g_GaryuSmokeAnim, {80, 80, 80, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicBurstSprite = {&g_GaryuSmokeAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicDustSprite = {&g_GaryuSmokeAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
s32 g_MagicFlashScales[FLASH_FRAMES] = {0xE00, 0x2200, 0x1000, 0x500};
#endif
