#ifndef MAGIC_CAREL_H
#define MAGIC_CAREL_H

#include "card_sparkle.h"

// The entries of this overlay differ in the picture, the palette and the sound.

#define SPARK_CLUT(row) (0x7807 + ((row) << 6)) // x 112, y 480 + row
#define SPARK_TPAGE 0x3A

void MagicUpdateTwoSparkles(void);

#endif
