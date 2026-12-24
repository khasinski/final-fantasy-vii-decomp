#ifndef RETAIL_MAGIC_FLARE_SUPER_H
#define RETAIL_MAGIC_FLARE_SUPER_H

#include "flare_spell.h"

extern s32 g_MagicTarget;
extern ColorFade g_MagicVeil; // color.cd: whether it is drawn

void MagicUpdateVeil(void);
void MagicDrawVeil(u8 r, u8 g, u8 b);
void MagicBeginSuperFlare(void);

#endif
