//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"
#include <psxsdk/inline_o.h>

typedef struct WorldSprite {
    /* 0x00 */ struct WorldSprite* next;
    /* 0x04 */ VECTOR position;
    /* 0x14 */ s16 speedX;
    /* 0x16 */ s16 speedY;
    /* 0x18 */ s16 speedZ;
    /* 0x1A */ s16 angle;
    /* 0x1C */ u8 frame;
    /* 0x1D */ u8 frameTime;
    /* 0x1E */ u8 lifetime;
    /* 0x1F */ u8 flat; // lies on the ground, others face the camera
    /* 0x20 */ s16 brightness;
    /* 0x24 */ POLY_FT4 prims[2];
} WorldSprite;

typedef struct {
    u8 frame;
    u8 lifetime;
    u8 unk2[2];
} WorldSpriteKind;

typedef struct {
    u8 time;
    u8 flags;
    u8 unk2[10];
} WorldSpriteFrame; // size: 0xC

typedef struct {
    /* 0x00 */ VECTOR position;
    /* 0x10 */ SVECTOR speed;
    /* 0x18 */ SVECTOR offset;
    /* 0x20 */ u16 angle;
} WorldEmitter;

#define EMITTER ((WorldEmitter*)0x1F800000)

extern WorldSprite* g_WorldFreeSprites;
extern WorldSprite* g_WorldSprites;
extern WorldSpriteKind g_WorldSpriteKinds[];
extern WorldSpriteFrame g_WorldSpriteFrames[];

void WorldSpriteCreate(s16 offsetAngle, s16 speedAngle, s16 kind, u8 flat) {
    MATRIX m;
    SVECTOR rotation;
    VECTOR out;
    WorldSprite* sprite;
    s32 i;
    s32 z;
    u16 angle;

    sprite = g_WorldFreeSprites;
    if (sprite == NULL) {
        return;
    }
    g_WorldFreeSprites = sprite->next;
    sprite->next = g_WorldSprites;
    g_WorldSprites = sprite;

    m.t[0] = m.t[1] = m.t[2] = 0;
    SetTransMatrix(&m);
    rotation.vx = rotation.vz = 0;
    rotation.vy = speedAngle;
    RotMatrix(&rotation, &m);
    SetRotMatrix(&m);
    gte_ldv0(&EMITTER->speed);
    gte_rt();
    gte_stlvnl(&out);
    sprite->speedX = out.vx;
    sprite->speedY = out.vy;
    sprite->speedZ = out.vz;
    sprite->position = EMITTER->position;
    rotation.vy = offsetAngle;
    RotMatrix(&rotation, &m);
    SetRotMatrix(&m);
    gte_ldv0(&EMITTER->offset);
    gte_rt();
    gte_stlvnl(&out);
    sprite->position.vx = EMITTER->position.vx + out.vx;
    sprite->position.vy = EMITTER->position.vy + out.vy;
    z = EMITTER->position.vz;
    angle = EMITTER->angle;
    angle ^= 0x800;
    z += out.vz;
    sprite->angle = angle;
    sprite->flat = flat;
    sprite->position.vz = z;
    sprite->frame = g_WorldSpriteKinds[kind].frame;
    sprite->lifetime = g_WorldSpriteKinds[kind].lifetime;
    sprite->frameTime = g_WorldSpriteFrames[sprite->frame].time & 0x7F;
    sprite->position.pad = 0;
    for (i = 0; i < 2; i++) {
        SetPolyFT4(&sprite->prims[i]);
        sprite->prims[i].r0 = sprite->prims[i].g0 = sprite->prims[i].b0 = sprite->brightness =
            ((g_WorldSpriteFrames[sprite->frame].flags & 0x1C) != 8) << 7;
    }
}
