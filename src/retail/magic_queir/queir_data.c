//! PSYQ=3.3 CC1=2.6.3
// Descriptors and settings of the effect queir.
#include "../magic/effect_data.h"
BattleSpriteDesc g_MagicDust = {
    -16, -32, 128, 128, 31, 31, 128, 128, 128, SPRITE_POLY, TPAGE(0, 1, 832, 0), getClut(128, 483),
};
MATRIX g_MagicDustMatrix = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
