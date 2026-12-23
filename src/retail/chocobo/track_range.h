#ifndef CHOCOBO_TRACK_RANGE_H
#define CHOCOBO_TRACK_RANGE_H

#include "chocobo_retail.h"

// The last segment in front of the camera; the first one behind it is g_ChocoboTrackHolder.unk4.
extern s32 g_ChocoboFirstSegment;
extern s32 g_ChocoboSegmentPrims;

void ChocoboDrawTrackSegmentRange(s32 start, s32 end);

#endif
