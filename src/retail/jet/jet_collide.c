//! PSYQ=3.3 FORCE_MEM=true FORCE_ADDR=true COMM=true

#include "jet_private.h"

VECTOR g_RideLeftPlaneNormal;
VECTOR g_RideRightPlaneNormal;
s32 g_RideLeftPlaneInsideRef;
s32 g_RideRightPlaneInsideRef;
s32 g_RideLeftPlaneDistance;
s32 g_RideRightPlaneDistance;
s32 g_RideLeftNormalLength;
s32 g_RideRightNormalLength;

#include "../ride_frustum.inc"
