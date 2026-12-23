#ifndef RETAIL_MAGIC_ESCAPE_H
#define RETAIL_MAGIC_ESCAPE_H

#include "effect.h"

typedef struct EscapeGridPt {
    s16 x;
    s16 y;
    s32 dist;
    s32 pad;
} EscapeGridPt;

typedef struct EscapeTile {
    POLY_FT4 poly[2];
    EscapeGridPt* v[4];
    SVECTOR pos;
    SVECTOR vel;
    SVECTOR rot;
    SVECTOR rotVel;
} EscapeTile;

extern u8 g_BattleStageHideFlags;

void MagicEscapeCopyScreen(void);
void MagicEscapeInit(void);
void MagicEscapeTick(void);
void MagicEscapeHideModels(void);

#endif
