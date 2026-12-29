#ifndef LIBAPI_COUNTER_PRIVATE_H
#define LIBAPI_COUNTER_PRIVATE_H

#include "common.h"
#include "psxsdk/types.h"
#include <libapi.h>

#define COUNTERS 3

typedef struct {
    u_short count;
    u_short : 16;
    u_short mode;
    u_short : 16;
    u_short target;
    u_short : 16;
    u_long : 32;
} RootCounter;

#ifdef VERSION_SAMPLER
extern u_long* LIBAPI_COUNTER_intc;
extern RootCounter* LIBAPI_COUNTER_timer;
extern u_long LIBAPI_COUNTER_rcntmask[4];
#endif

#endif
