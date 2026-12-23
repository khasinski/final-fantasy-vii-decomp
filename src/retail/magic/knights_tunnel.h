#ifndef RETAIL_MAGIC_KNIGHTS_TUNNEL_H
#define RETAIL_MAGIC_KNIGHTS_TUNNEL_H

#include "knights.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

// A tunnel of textured rings that a knight attacks in.
typedef struct {
    CVECTOR color;
    SVECTOR rot;
    SVECTOR spin; // added to rot every frame
    VECTOR scale;
    s16 fadeIn;
    s16 hold;
    s16 fadeOut;
    s16 speed;
    s16 startZ;
    s16 segments;
    s16 style; // KnightTunnelStyle
    s16 startScroll;
} KnightTunnel;

// A model that turns in the middle of the tunnel.
typedef struct {
    SVECTOR rot;
    SVECTOR spin;
    s16 fadeIn;
    s16 hold;
    s16 fadeOut;
    s16 model;
} KnightTunnelCore;

// A model whose faces are drawn apart from each other.
typedef struct {
    ModelRenderDesc base;
    SVECTOR* faceOffsets; // added to the vertices, one per face
} MovedModelRenderDesc;

typedef struct {
    s16 startFrame;
    s16 frame;
    union {
        KnightTunnel* tunnel;
        SVECTOR pos;
        struct {
            s16 fadeIn;
            s16 hold;
            s16 fadeOut;
        } time;
    } u;
    s16 distance;
    s16 drift; // written only
    s16 angle;
    s16 pad12;
    KnightTunnelCore* core;
    s16 pad18[4];
} KnightTunnelEffect;

typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX mat;
} KnightSpinWork;

typedef struct {
    VECTOR scale;
    MATRIX mat;
} KnightScaleWork;

extern KnightTunnelEffect g_BattleEffectSlots[];

void MagicSpawnTunnel(KnightTunnel* tunnel);
void MagicEmitTunnelRays(void);
void MagicGatherTunnelRays(void);

#endif
