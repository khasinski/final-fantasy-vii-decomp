#ifndef RETAIL_MAGIC_ESCAPE_H
#define RETAIL_MAGIC_ESCAPE_H

#include "effect.h"

#define TILE_COUNT 840

typedef struct EscapeGridPt {
    DVECTOR pos;
    s32 distance; // from the middle of the screen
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
extern s32 g_MagicEscapeBuffer;
extern s32 g_MagicEscapeWave;
extern VECTOR g_MagicEscapeScale;
extern EscapeGridPt g_MagicEscapeGrid[22][41];
extern EscapeTile g_MagicEscapeTiles[TILE_COUNT];
extern POLY_F4 g_MagicEscapeFadePoly[2];

void MagicCopyScreen(void);
void MagicInitEscape(void);
void MagicUpdateEscape(void);
void MagicHideModels(void);

#endif
