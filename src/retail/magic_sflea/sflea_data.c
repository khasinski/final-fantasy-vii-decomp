//! PSYQ=3.3 CC1=2.6.3
// Descriptors of the effect sflea.
#include "../magic/effect_data.h"

extern SpriteAnim g_SfleaLensAnim;
extern SpriteAnim g_SfleaFlareRingAnim;
extern SpriteAnim g_SfleaGlintAnim;

SpriteRenderDesc g_MagicLens = {&g_SfleaLensAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicFlareRing = {&g_SfleaFlareRingAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicGlint = {&g_SfleaGlintAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicSpark = {&g_SfleaGlintAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
