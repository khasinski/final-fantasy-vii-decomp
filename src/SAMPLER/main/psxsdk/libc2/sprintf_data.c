//! PSYQ=3.3
#include "common.h"

// The data of sprintf, whose code in this demo comes from an older MIPS compiler and stays assembly.

typedef struct {
    u32 left : 1;
    u32 plus : 1;
    u32 alt : 1;
    u32 zero : 1;
    u32 hasPrec : 1;
    u32 isShort : 1;
    u32 isLong : 1;
    u32 isLongDouble : 1;
    u8 sign;
    s32 width;
    s32 prec;
} FormatSpec;

// Copied at every '%', before the flags are read.
FormatSpec LIBC2_SPRINTF_default_fmt = {0};
char LIBC2_SPRINTF_upperDigits[] = "0123456789ABCDEF"; // %X and %p
char LIBC2_SPRINTF_lowerDigits[] = "0123456789abcdef"; // %x
