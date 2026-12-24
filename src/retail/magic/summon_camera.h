#ifndef RETAIL_MAGIC_SUMMON_CAMERA_H
#define RETAIL_MAGIC_SUMMON_CAMERA_H

#include <common.h>
#include <libgte.h>

// The camera of a summon. The units camera*.c, script*.c, ease*.c and shake*.c exist in variants, of which every overlay
// has one each.

// Starts a script for the camera. "scene" places its positions in the battle, "actor" is the caster.
void MagicSpawnCamera(s16* script, MATRIX* scene, s32 actor);
s32 MagicReadScriptValue(s16** script);

// Bends a linear progress of 0 to 4096. The sign of the strength selects a soft start or a soft end, its high byte how
// often the curve is applied and its low byte how much of it is mixed in.
s32 MagicEaseCamera(s32 progress, s32 strength);

// Shakes the view: "rise", "hold" and "fall" are frames.
void MagicSpawnShake(s32 strength, s32 rise, s32 hold, s32 fall);

#endif
