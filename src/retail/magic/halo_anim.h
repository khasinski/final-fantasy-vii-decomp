// Twelve pictures of 128 x 128 texels on three pages. cell: SPRITE_CELL or SPRITE_PLAIN_CELL
#ifndef RETAIL_MAGIC_HALO_ANIM_H
#define RETAIL_MAGIC_HALO_ANIM_H

#include "effect_data.h"

#define HALO_PAGE(cell, x)                                                                                             \
    cell(128, SPRITE_TRANS, 0, 0, TPAGE(0, 1, x, 0), getClut(128, 482)),                                               \
        cell(128, SPRITE_TRANS, 1, 0, TPAGE(0, 1, x, 0), getClut(128, 482)),                                           \
        cell(128, SPRITE_TRANS, 0, 1, TPAGE(0, 1, x, 0), getClut(128, 482)),                                           \
        cell(128, SPRITE_TRANS, 1, 1, TPAGE(0, 1, x, 0), getClut(128, 482))
#define HALO_ANIM(cell)                                                                                                \
    {                                                                                                                  \
        SPRITE_ANIM_MARK, 12, {HALO_PAGE(cell, 768), HALO_PAGE(cell, 832), HALO_PAGE(cell, 896)},                      \
    }

#endif
