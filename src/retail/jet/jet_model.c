//! PSYQ=3.3 FORCE_MEM=true FORCE_ADDR=true COMM=true

#include "jet_private.h"

s32 g_RideTriangleCursor;
u32 g_RideModelCount;
RideTriangle* g_RideTriangles;
RideModel g_RideModelPool[140];
s32 g_RideTexturedTriCursor;
RideTexturedTriangle* g_RideTexturedTris;
RideModelInfo* g_RideModelInfo;

#include "../ride_models.inc"
