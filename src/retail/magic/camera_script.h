#ifndef RETAIL_MAGIC_CAMERA_SCRIPT_H
#define RETAIL_MAGIC_CAMERA_SCRIPT_H

// The commands of script.c that the summons of the demo do not have. As there, CAM_FIXED_EASE and CAM_NO_PROJECTION
// choose the variant of the interpreter. A duration may be CAM_VAR(n).
#include <magic/magic_private.h>

#define CAM_DOLLY_TO(path, frames, x, y, z) (path) | CAM_OP_DOLLY_TO, frames, x, y, z
#define CAM_ACCEL_TO(path, frames, x, y, z) (path) | CAM_OP_ACCEL_TO, frames, x, y, z
#ifdef CAM_FIXED_EASE
#define CAM_EASE_TO(path, frames, x, y, z) (path) | CAM_OP_EASE_TO, frames, x, y, z
#else
#define CAM_EASE_TO(path, frames, ease, x, y, z) (path) | CAM_OP_EASE_TO, frames, ease, x, y, z
#endif
#ifdef CAM_NO_PROJECTION
#define CAM_RELEASE(path, frames) (path) | 8, frames
#else
#define CAM_PROJECTION(path, distance) (path) | 8, distance
#define CAM_RELEASE(path, frames) (path) | 9, frames
#endif

#endif
