#include "highway_private.h"

// VSync(1) writes this word between the model renderer and the GTE primitives.
s32 g_HighwayLastVSync = 0;

// The first byte selects the packet buffer. The model renderer reads the OT
// pointer in the next word. The field engine has a second parameter of 14.
u8 g_KawaiBufferIndex[1] = {0};
u8 g_KawaiParam0 = 12;
u8 g_KawaiParam1 = 0;
OT_TYPE* g_KawaiOt = NULL;
void* g_KawaiHandlers = NULL;

#define KAWAI_TABLES g_HighwayKawaiTables
#include "../kawai_tables.inc"
