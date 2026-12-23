// The shot of koudan1 and koudan2: its parts and its tail, one picture each.
// SHOT_TEXELS(size, n): the texels that a side of cell n shows
#ifndef RETAIL_MAGIC_SHOT_ANIMS_H
#define RETAIL_MAGIC_SHOT_ANIMS_H

#include "effect_data.h"

#define SHOT_PAGE(x) TPAGE(0, 1, x, 0)
#define SHOT_PALETTE(row) getClut(128, 480 + (row))
#define SHOT_CELL(size, column, row, page, palette)                                                                    \
    SPRITE_FRAME(SPRITE_TRANS, -(size) / 2, -(size) / 2, (column) * (size), (row) * (size), page, palette, size,       \
                 SHOT_TEXELS(size, column), size, SHOT_TEXELS(size, row))
// A quarter of a picture of 224 x 224 texels
#define SHOT_QUARTER(flags, x, y, u, v, palette)                                                                       \
    SPRITE_QUAD((flags) | SPRITE_TRANS, x, y, u, v, SHOT_PAGE(832), palette, 112, SHOT_TEXELS(112, 0), 112,            \
                SHOT_TEXELS(112, 0))

SPRITE_ANIM(1) g_MagicShotHead = {
    SPRITE_ANIM_MARK, 1, {SHOT_CELL(64, 0, 0, SHOT_PAGE(768), SHOT_PALETTE(0))},
};

SPRITE_ANIM(1) g_MagicShotHalo = {
    SPRITE_ANIM_MARK, 1, {SHOT_CELL(64, 0, 0, SHOT_PAGE(960), SHOT_PALETTE(13))},
};

SPRITE_ANIM(1) g_MagicShotCore = {
    SPRITE_ANIM_MARK, 1, {SHOT_CELL(128, 0, 0, SHOT_PAGE(832), SHOT_PALETTE(10))},
};

SPRITE_ANIM_OF(1, 4) g_MagicShotCoreGlow = {
    SPRITE_ANIM_MARK, 1, {
        {0, 4, {
            SHOT_QUARTER(0, -112, -112, 136, 8, SHOT_PALETTE(12)),
            SHOT_QUARTER(SPRITE_FLIP_U, 0, -112, 136, 8, SHOT_PALETTE(12)),
            SHOT_QUARTER(SPRITE_FLIP_U | SPRITE_FLIP_V, 0, 0, 136, 8, SHOT_PALETTE(12)),
            SHOT_QUARTER(SPRITE_FLIP_V, -112, 0, 136, 8, SHOT_PALETTE(12)),
        }},
    },
};

SPRITE_ANIM(1) g_MagicShotTail0 = {
    SPRITE_ANIM_MARK, 1, {SHOT_CELL(64, 1, 0, SHOT_PAGE(768), SHOT_PALETTE(1))},
};

SPRITE_ANIM(1) g_MagicShotTail1 = {
    SPRITE_ANIM_MARK, 1, {SHOT_CELL(64, 2, 0, SHOT_PAGE(768), SHOT_PALETTE(2))},
};

SPRITE_ANIM(1) g_MagicShotTail2 = {
    SPRITE_ANIM_MARK, 1, {SHOT_CELL(64, 3, 0, SHOT_PAGE(768), SHOT_PALETTE(3))},
};

SPRITE_ANIM(1) g_MagicShotTail3 = {
    SPRITE_ANIM_MARK, 1, {SHOT_CELL(32, 0, 2, SHOT_PAGE(768), SHOT_PALETTE(4))},
};

SPRITE_ANIM(1) g_MagicShotTail4 = {
    SPRITE_ANIM_MARK, 1, {SHOT_CELL(32, 1, 2, SHOT_PAGE(768), SHOT_PALETTE(5))},
};

SPRITE_ANIM(1) g_MagicShotTail5 = {
    SPRITE_ANIM_MARK, 1, {SHOT_CELL(128, 0, 1, SHOT_PAGE(768), SHOT_PALETTE(6))},
};

SPRITE_ANIM(1) g_MagicShotTail6 = {
    SPRITE_ANIM_MARK, 1, {SHOT_CELL(64, 1, 1, SHOT_PAGE(768), SHOT_PALETTE(7))},
};

SPRITE_ANIM(1) g_MagicShotTail7 = {
    SPRITE_ANIM_MARK, 1, {SHOT_CELL(64, 2, 1, SHOT_PAGE(768), SHOT_PALETTE(8))},
};

SPRITE_ANIM(1) g_MagicShotTail8 = {
    SPRITE_ANIM_MARK, 1, {SHOT_CELL(128, 1, 1, SHOT_PAGE(768), SHOT_PALETTE(9))},
};

SPRITE_ANIM_OF(1, 4) g_MagicShotTail9 = {
    SPRITE_ANIM_MARK, 1, {
        {0, 4, {
            SHOT_QUARTER(0, -112, -112, 0, 128, SHOT_PALETTE(11)),
            SHOT_QUARTER(SPRITE_FLIP_U, 0, -112, 0, 128, SHOT_PALETTE(11)),
            SHOT_QUARTER(SPRITE_FLIP_V, -112, 0, 0, 128, SHOT_PALETTE(11)),
            SHOT_QUARTER(SPRITE_FLIP_U | SPRITE_FLIP_V, 0, 0, 0, 128, SHOT_PALETTE(11)),
        }},
    },
};

#endif
