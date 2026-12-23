#ifndef RETAIL_MAGIC_CAMERA_SCRIPT_H
#define RETAIL_MAGIC_CAMERA_SCRIPT_H

// The commands of a camera script that script.c has on top of those in magic_private.h.
#include <magic/magic_private.h>

// Keeps the distance to the other path on the way.
#define CAM_DOLLY_TO(path, frames, x, y, z) (path) | CAM_OP_DOLLY_TO, frames, x, y, z
#define CAM_ACCEL_TO(path, frames, x, y, z) (path) | CAM_OP_ACCEL_TO, frames, x, y, z
#define CAM_EASE_TO(path, frames, ease, x, y, z) (path) | CAM_OP_EASE_TO, frames, ease, x, y, z
#define CAM_PROJECTION(path, distance) (path) | 8, distance
#define CAM_RELEASE(path, frames) (path) | 9, frames   // leaves the camera to the battle
#define CAM_RELEASE_8(path, frames) (path) | 8, frames // the same where script.c has CAM_NO_PROJECTION

#endif
