//! PSYQ=3.3 CC1=2.6.3
// Descriptors of the effect raise.
#include "../magic/effect_data.h"

extern SpriteAnim g_RaiseFeatherAnim;

BattleSpriteDesc g_MagicSmoke = {
    -16, -16, 0, 64, 31, 31, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 1, 640, 256), getClut(112, 483),
};
BattleSpriteDesc g_MagicVapour = {
    -16, -16, 0, 64, 31, 31, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 1, 640, 256), getClut(112, 483),
};
SpriteRenderDesc g_MagicFeather = {&g_RaiseFeatherAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
