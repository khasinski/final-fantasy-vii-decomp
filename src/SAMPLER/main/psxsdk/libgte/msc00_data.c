//! PSYQ=3.3
#include "common.h"

// InitGeom, in assembly, keeps its return address in the first word while it calls _patch_gte.
u32 LIBGTE_MSC00_SAVERA[4] = {0};
