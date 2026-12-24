//! PSYQ=3.5
#include "libspu_private.h"
#include <libetc.h>

void _SpuDataCallback(void (*arg0)()) { DMACallback(4, arg0); }
