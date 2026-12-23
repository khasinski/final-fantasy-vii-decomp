// Sprites of the world map: smoke, splashes, dust
#ifndef WORLD_SPRITE_H
#define WORLD_SPRITE_H

#include "world_private.h"

typedef struct WorldSprite {
    /* 0x00 */ struct WorldSprite* next;
    /* 0x04 */ VECTOR position; // pad is set when a sprite has started to burn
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

typedef struct {
    u8 frame;
    u8 flat;
    u8 unk2[2];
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
    u16 clut;
    u16 unkA;
} WorldSpriteFrame; // size: 0xC

typedef struct {
    /* 0x00 */ VECTOR position;
    /* 0x10 */ SVECTOR speed;
    /* 0x18 */ SVECTOR offset;
    /* 0x20 */ u16 angle;
} WorldEmitter;

#define EMITTER ((WorldEmitter*)0x1F800000)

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

extern WorldSprite* g_WorldFreeSprites;
extern WorldSprite* g_WorldSprites;
extern WorldSprite* g_WorldFinishedSprites;
extern WorldSprite* g_WorldLastFinishedSprite;
extern s32 g_WorldSpriteTime;
extern WorldSpriteKind g_WorldSpriteKinds[];
extern WorldSpriteFrame g_WorldSpriteFrames[];

void WorldSpriteCreate(s16 offsetAngle, s16 speedAngle, s16 kind, u8 gravity);

#endif
