//! PSYQ=3.5
#include "libspu_private.h"
#include <libetc.h>

void _SpuDataCallback(void (*callback)()) { DMACallback(4, callback); }
