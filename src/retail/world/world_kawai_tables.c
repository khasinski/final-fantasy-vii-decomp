//! PSYQ=3.3 CC1=2.6.3
// The state and the tables of the model renderer, which the world map shares with the field.
#include "world_private.h"

u8 g_WorldKawaiBufferIndex[1] = {0};
u8 g_WorldKawaiParam0 = 12;
u8 g_WorldKawaiParam1 = 0;
OT_TYPE* g_WorldKawaiOt = NULL;
void* g_WorldKawaiHandlers = NULL;

#define KAWAI_TABLES g_WorldKawaiTables
#include "../kawai_tables.inc"
void* g_WorldKawaiClippedVertices = KAWAI_CLIPPED_VERTICES;
