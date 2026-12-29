#ifndef GUIDE_DETAIL_MOVIE_H
#define GUIDE_DETAIL_MOVIE_H

#include "audio.h"
#include "file.h"
#include "monster.h"
#include "movie.h"

extern RECT g_MovieScreen;
extern char g_RandomBgPath[];
extern u8 g_AlternateBody[];
extern s16 g_GuideSequence;
extern u8 g_PreviewBuf[];
extern GuideCursor g_Cursor[];
extern s16 g_Sprites[];
extern u16 g_Input1, g_PageFlags;
extern GuideWindow g_Window3, g_Window4;

s32 g_PrevCursorX, g_PrevCursorY;
s32 g_DetailPage, g_MonsterPad, g_DetailHidden;
s32 g_MonsterDetailWait, g_DetailState, g_DetailAction;

void GuideGoBack(void);
s32 GuideHitTestHeroToggle(void);
void GuideFormatHeroDetail(s32 page);
void GuideFormatSummonDetail(s32 page);

#endif
