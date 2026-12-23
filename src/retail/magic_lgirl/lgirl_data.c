//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect lgirl, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 896, 0)
#define PALETTE(row) getClut(128, 480 + (row))

extern SpriteAnim g_LgirlGlowAnim;

static SPRITE_ANIM(1) s_KissAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE, PALETTE(0), 64, 63, 64, 63),
    },
};

SpriteRenderDesc g_MagicGlow = {&g_LgirlGlowAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicKiss = {(SpriteAnim*)&s_KissAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicRing = {(SpriteAnim*)&s_KissAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
