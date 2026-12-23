//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect to_seki.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has to_seki_data_jp.c
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 832, 0)
#define PALETTE(row) getClut(128, 481 + (row))

extern s32 g_ToSekiStoneModel[];

// g_MagicDustFrames is its number of frames.
static SPRITE_ANIM(8) s_DustAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE, PALETTE(0)),
    },
};

SpriteRenderDesc g_MagicDust = {(SpriteAnim*)&s_DustAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
ModelRenderDesc g_MagicStone = {g_ToSekiStoneModel, 0, 0, 128, TPAGE(0, 1, 0, 0), 0};
VECTOR g_MagicStoneScale = {0xA00, 0xA00, 0xA00};
#endif
