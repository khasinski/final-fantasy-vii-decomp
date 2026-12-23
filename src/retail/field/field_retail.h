#ifndef FIELD_RETAIL_H
#define FIELD_RETAIL_H
// FIELD of the retail game. Since the international release the exits of a map can have arrows.
#include <game.h>
#include <libgpu.h>

#define NUM_EXIT_ARROWS 12

typedef struct {
    // First the arrows in the middle of the gateways, then those at the places listed in the triggers of the map.
    SPRT_16 sprites[NUM_EXIT_ARROWS * 2];
    DR_MODE drawMode;
} FieldArrowPrims;

#ifdef RETAIL_JP
#include "field/field_private.h"
#else
// The render data of the demos has no arrows. They stand before otFadeDrenv, and the macro puts them there without
// a second copy of the header.
#define otFadeDrenv arrowsStart[0]; FieldArrowPrims arrows; OT_TYPE otFadeDrenv
#include "field/field_private.h"
#undef otFadeDrenv

void FieldArrowsInit(SPRT_16* sprite, DR_MODE* drawMode);
void FieldArrowsAddToRender(FieldRenderData* renderData, MATRIX* matrix, FieldGateway* gateways);
#endif

#endif
