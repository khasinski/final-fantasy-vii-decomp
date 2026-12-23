//! PSYQ=3.6 CC1=2.7.2 G=8 COMM=true
#ifndef RETAIL_JP
#define KERNEL_RETAIL_TEXT
#if defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_FR) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define KERNEL_TEXT_CAPACITY 0x5F60
#else
#define KERNEL_TEXT_CAPACITY 0x5E00
#endif

#define ENEMY_NAME_SIZE 32
#include "battle/battle_private.h"
extern s32 g_FFTextLetterOffset;
extern s32 g_FFTextNumberOffset;
s32 BattleCopyMessageWithArgs(u8* dst, const u8* src, const u16* args);

#include "../../PREVIEWS/main/kernel.c"
#endif
