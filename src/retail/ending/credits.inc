#include "../../PREVIEWS/overlays/ending/script.h"

s16 script_ending_credits[] = {
#if defined(RETAIL_JP_INT)
#include "credits/jp_int.inc"
#elif defined(RETAIL_USA)
#include "credits/usa.inc"
#elif defined(RETAIL_PAL)
#include "credits/pal.inc"
#else
#include "credits/pal_de.inc"
#endif
};
