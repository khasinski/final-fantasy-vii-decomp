//! PSYQ=3.3 CC1=2.6.3
// Animations and descriptors of the effect utagoe.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

static SPRITE_ANIM_OF(1, 4) s_NoteAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -64, -128, 0, 0, PAGE, PALETTE(0), 128, 128, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, -64, 0, 64, PAGE, PALETTE(0), 128, 128, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, 0, 0, 128, PAGE, PALETTE(0), 128, 128, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, 64, 0, 192, PAGE, PALETTE(0), 128, 128, 64, 63),
        }},
    },
};

SpriteRenderDesc g_MagicNote = {(SpriteAnim*)&s_NoteAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
