#ifndef MAGIC_GTE_FAR_COLOR_H
#define MAGIC_GTE_FAR_COLOR_H

#include <psxsdk/inline_c.h>

// The SDK macro that our copy of inline_c.h does not have.
#define gte_SetFarColor(r, g, b)                                                                                       \
    __asm__ volatile("sll $12, %0, 4;"                                                                                 \
                     "sll $13, %1, 4;"                                                                                 \
                     "sll $14, %2, 4;"                                                                                 \
                     "ctc2 $12, $21;"                                                                                  \
                     "ctc2 $13, $22;"                                                                                  \
                     "ctc2 $14, $23"                                                                                   \
                     :                                                                                                 \
                     : "r"(r), "r"(g), "r"(b)                                                                          \
                     : "$12", "$13", "$14")

#endif
