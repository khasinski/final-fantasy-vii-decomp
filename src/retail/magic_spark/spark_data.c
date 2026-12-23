//! PSYQ=3.3 CC1=2.6.3
// Descriptors of the effect spark.
#include "../magic/effect_data.h"

extern SpriteAnim g_SparkBeamStartAnim;
extern SpriteAnim g_SparkBeamEndAnim;
extern SpriteAnim g_SparkSmokeAnim;
extern SpriteAnim g_SparkMistAnim;

SpriteRenderDesc g_MagicBeamStart = {&g_SparkBeamStartAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicBeamEnd = {&g_SparkBeamEndAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicSmokeSprite = {&g_SparkSmokeAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicMistSprite = {&g_SparkMistAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
