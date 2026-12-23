//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect death, after its pictures and models.
#include "../magic/effect_data.h"

extern SpriteAnim g_DeathSkullOutAnim;

SVECTOR g_MagicDeathGrip = {0, 0, 0};
SVECTOR g_MagicDeathTip = {0, 50, -470};
VECTOR g_MagicDeathForward = {0, 0, -0x1000};
SpriteRenderDesc g_MagicSkullOut = {&g_DeathSkullOutAnim, {48, 48, 48, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicSkullRing = {&g_DeathSkullOutAnim, {48, 48, 48, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicSkullIn = {&g_DeathSkullOutAnim, {48, 48, 48, SPRITE_POLY_TRANS}};
