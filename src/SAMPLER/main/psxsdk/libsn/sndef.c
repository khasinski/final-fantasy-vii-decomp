//! PSYQ=3.3
#include "common.h"

// Settings of the SN startup code. It takes the stack out of the heap it passes to InitHeap.
u32 LIBSN_SNDEF__stacksize = 0x8000;
// 8 MB, the memory of a development machine. Nothing reads it: the startup has its own table, with 2 MB.
u32 LIBSN_SNDEF__ramsize = 0x800000;
