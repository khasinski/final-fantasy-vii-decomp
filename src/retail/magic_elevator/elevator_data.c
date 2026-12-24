//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect elevator, after its pictures and models.
#include "../magic/effect_data.h"

#define TEXTURE_PAGE TPAGE(0, 1, 768, 256)
#define PALETTE_112(row) getClut(112, 480 + (row))

static SPRITE_ANIM(8) s_FlashAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 0, TEXTURE_PAGE, PALETTE_112(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 0, TEXTURE_PAGE, PALETTE_112(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 0, TEXTURE_PAGE, PALETTE_112(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 0, TEXTURE_PAGE, PALETTE_112(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 0, TEXTURE_PAGE, PALETTE_112(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 0, TEXTURE_PAGE, PALETTE_112(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 0, TEXTURE_PAGE, PALETTE_112(0), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 0, TEXTURE_PAGE, PALETTE_112(0), 32, 31, 32, 31),
    },
};

SVECTOR g_MagicLiftCenter = {0, 0, 1700};
SVECTOR g_MagicSplinterShape[3] = {{0, -50, 0}, {-50, 50, 0}, {50, 50, 0}};
SpriteRenderDesc g_MagicFlash = {(SpriteAnim*)&s_FlashAnim, {128, 128, 128, SPRITE_POLY_TRANS}, 0, 1536};
SVECTOR g_MagicOrigin = {0, 0, 0};
SVECTOR g_MagicSplinterAngles = {0, 0, 0};
VECTOR g_MagicSplinterScale = {0x200, 0x200, 0x200};
