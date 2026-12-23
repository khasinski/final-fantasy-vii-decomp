//! PSYQ=3.3 CC1=2.6.3
// Descriptors of the effect sldfang.
#include "../magic/effect_data.h"

extern SpriteAnim g_SldfangDustAnim;
extern SpriteAnim g_SldfangSparkAnim;

SpriteRenderDesc g_MagicDust = {&g_SldfangDustAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicSparkSprite = {&g_SldfangSparkAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
