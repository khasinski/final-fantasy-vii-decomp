#ifndef RETAIL_SNOW_RIDER_H
#define RETAIL_SNOW_RIDER_H

#include "tile.h"
#include "yaw.h"

#define SNOW_PAD_SHARP 0xC // L1 and R1
#define SNOW_PAD_JUMP 0x40
#define SNOW_PAD_UP 0x1000
#define SNOW_PAD_RIGHT 0x2000
#define SNOW_PAD_BRAKE 0x4080
#define SNOW_PAD_LEFT 0x8000

#define SNOW_SURFACE_SLIPPERY 8

// States of the rider that the code enters. The scripts enter the others.
enum {
    SNOW_STATE_IDLE = 1,
    SNOW_STATE_PUSH,
    SNOW_STATE_JUMP,
    SNOW_STATE_JUMP_RIGHT,
    SNOW_STATE_JUMP_LEFT,
    SNOW_STATE_TRICK,
    SNOW_STATE_TURN_LEFT = 17,
    SNOW_STATE_TURN_RIGHT,
    SNOW_STATE_CROUCH = 22,
    SNOW_STATE_SPIN_LEFT,
    SNOW_STATE_SPIN_RIGHT
};

// Work area in the scratchpad while the rider moves.
typedef struct {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ VECTOR vector;
    /* 0x30 */ u8 pad30[0x10];
    /* 0x40 */ MATRIX matrix;
    /* 0x60 */ MATRIX yaw;
} SnowRiderWork;

extern u8 g_SnowSurfaceType;
extern u8 g_SnowBranch;     // which way the script of the rider goes on
extern u8 g_SnowScriptFlag; // set by the script, for the code of the state

void SnowRunScript(void);
void SnowAlignYawToVel(SnowRider* rider);

#endif
