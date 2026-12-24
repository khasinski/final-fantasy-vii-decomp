#ifndef RETAIL_MAGIC_FLARE_SUPER_H
#define RETAIL_MAGIC_FLARE_SUPER_H

#include "flare_spell.h"

extern s32 g_MagicTarget;
extern CVECTOR g_MagicVeilColor; // cd: whether it is drawn
extern s16 g_MagicVeilLevel;

void MagicUpdateVeil(void);
void MagicDrawVeil(u8 r, u8 g, u8 b);
void MagicBeginSuperFlare(void);

#endif
