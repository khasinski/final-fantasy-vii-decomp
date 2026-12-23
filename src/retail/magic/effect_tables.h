#ifndef RETAIL_MAGIC_EFFECT_TABLES_H
#define RETAIL_MAGIC_EFFECT_TABLES_H

// More words for the data files of the effects: camera scripts and primitives that are ready in the data.
#include "effect_data.h"

// The commands that magic_private.h has no words for. See script.c. path: CAM_EYE or CAM_TARGET
#define CAM_DOLLY_TO(path, frames, x, y, z) (path) | CAM_OP_DOLLY_TO, frames, x, y, z
#define CAM_ACCEL_TO(path, frames, x, y, z) (path) | CAM_OP_ACCEL_TO, frames, x, y, z
#define CAM_EASE_TO(path, frames, ease, x, y, z) (path) | CAM_OP_EASE_TO, frames, ease, x, y, z
#define CAM_RELEASE(path, frames) (path) | 9, frames     // the camera is left to the battle for so long
#define CAM_RELEASE_OLD(path, frames) (path) | 8, frames // in the scripts without projection

#define SPRITE_CLUT_BIAS 0x8000 // SpriteRenderDesc.frameIndex: clutBias counts

// First word and command byte of a primitive
#define PRIM_LENGTH(words) ((words) << 24)
#define PRIM_POLY_F4 0x28
#define PRIM_POLY_FT4 0x2C
#define PRIM_TILE 0x60
#define PRIM_TRANS 0x2 // or'ed into the command: translucent

#endif
