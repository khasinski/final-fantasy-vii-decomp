//! PSYQ=3.3 FORCE_MEM=true FORCE_ADDR=true COMM=true

#include "jet_private.h"

RideNode g_RideNodeListHeads[10];
RideNode g_RideNodePool[200];
s16 g_RideNodeFreeList[200];
s16 g_RideNextFreeNode;
RideNode g_RideNodeListTails[10];
RideNode g_RideRootNode;

#include "../ride_nodes.inc"
