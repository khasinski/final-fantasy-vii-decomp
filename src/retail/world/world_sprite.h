// Sprites of the world map: smoke, splashes, dust
#ifndef WORLD_SPRITE_H
#define WORLD_SPRITE_H

#include "world_private.h"

typedef struct WorldSprite {
    /* 0x00 */ struct WorldSprite* next;
    /* 0x04 */ VECTOR position;
    /* 0x14 */ s16 speedX;
    /* 0x16 */ s16 speedY;
    /* 0x18 */ s16 speedZ;
    /* 0x1A */ s16 angle;
    /* 0x1C */ u8 frame;
    /* 0x1D */ u8 frameTime;
    /* 0x1E */ u8 flat; // lies on the ground, others face the camera
    /* 0x1F */ u8 gravity;
    /* 0x20 */ s16 brightness;
    /* 0x24 */ POLY_FT4 prims[2];
} WorldSprite;

// Set once a sprite is at its brightest or falls; the position has a word to spare
#define HAS_PEAKED(sprite) ((sprite)->position.pad)

typedef struct {
    u8 frame;
    u8 flat;
    u16 unused; // always 0
} WorldSpriteKind;

typedef struct {
    u8 time;  // with FRAME_FIRST
    u8 flags; // blending in the low 2 bits, then a FRAME_ kind
    u8 width; // in units of 16
    u8 height;
    u8 u0;
    u8 v0;
    u8 u1;
    u8 v1;
    s32 clut;
} WorldSpriteFrame; // size: 0xC

// Where the next sprite starts, in the scratchpad
#define EMITTER_POSITION ((VECTOR*)0x1F800000)
#define EMITTER_SPEED ((SVECTOR*)0x1F800010)
#define EMITTER_OFFSET ((SVECTOR*)0x1F800018)
#define EMITTER_ANGLE (*(u16*)0x1F800020)

enum { FRAME_FIRST = 0x80 };
enum {
    FRAME_GROW = 4,
    FRAME_LIGHT_UP = 8,
    FRAME_FALL = 12,
    FRAME_FADE_FAST = 16,
    FRAME_FADE = 20,
    FRAME_PULSE = 24,
    FRAME_KIND = 0x1C
};

typedef struct {
    s8 model; // which it follows
    s8 effect;
    s8 interval; // 0 when it is off
    s8 timer;
} WorldSmoke;

#define NUM_SPRITES 32

extern WorldSprite g_WorldSpritePool[NUM_SPRITES];
extern WorldSmoke g_WorldSmoke[2];
extern WorldSprite* g_WorldFreeSprites;
extern WorldSprite* g_WorldSprites;
extern WorldSprite* g_WorldFinishedSprites;
extern WorldSprite* g_WorldLastFinishedSprite;
extern s32 g_WorldSpriteTime;
extern WorldSpriteKind g_WorldSpriteKinds[];
extern WorldSpriteFrame g_WorldSpriteFrames[];

void WorldSpriteCreate(s16 offsetAngle, s16 speedAngle, s16 kind, u8 gravity);

#endif
