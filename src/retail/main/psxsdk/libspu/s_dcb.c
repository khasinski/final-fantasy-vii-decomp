//! PSYQ=3.5
//! GUIDE: PSYQ=4.0 CC1=2.6.3 O=1 G=8 COMM=true
#include "libspu_private.h"
#include <libetc.h>

void _SpuDataCallback(void (*callback)()) { DMACallback(4, callback); }
