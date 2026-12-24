#ifndef RETAIL_MAGIC_TARGETS_H
#define RETAIL_MAGIC_TARGETS_H

#include <common.h>
#include <libgte.h>

// The middle of all actors in the mask, which must not be empty
void MagicGetTargetCenter(s16 mask, SVECTOR* center);
// A point about "length" above the origin, at most "spread" nearer or farther and up to 35 degrees off the vertical
void MagicRandomOffset(s16 length, s16 spread, SVECTOR* offset);

#endif
