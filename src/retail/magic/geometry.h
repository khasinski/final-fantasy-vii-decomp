#ifndef RETAIL_MAGIC_GEOMETRY_H
#define RETAIL_MAGIC_GEOMETRY_H

#include <common.h>
#include <libgte.h>

#define FIXED_MUL(a, b) (((a) * (b)) >> 12)

// Where the models of thrown and shot things point before MagicGetRotationAxis turns them
extern VECTOR g_MagicForward;

// The way from b to the point at the given distance from a, on the line through both
void MagicExtendLine(SVECTOR* a, SVECTOR* b, s32 distance, SVECTOR* out);
// The distance to the plane through "origin" along the negative Y axis
s16 MagicVerticalDistance(SVECTOR* point, SVECTOR* origin, VECTOR* normal);
// From the space of a bone, which holds the view, to the battle's
void MagicGetBonePoint(MATRIX* bone, SVECTOR* point, SVECTOR* out);

#endif
