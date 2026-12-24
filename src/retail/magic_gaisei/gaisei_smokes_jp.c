//! PSYQ=3.3 CC1=2.6.3
// The animations of the two kinds of smoke. The first Japanese release has the table in front of the code.
#ifdef RETAIL_JP
#include "../magic/effect_data.h"
#include "../magic/gaisei.h"

extern SpriteAnim g_GaiseiSmokeAnim0;
extern SpriteAnim g_GaiseiSmokeAnim1;

MagicSmokeAnims g_MagicSmokeAnims = {{&g_GaiseiSmokeAnim0, &g_GaiseiSmokeAnim1}};
#endif
