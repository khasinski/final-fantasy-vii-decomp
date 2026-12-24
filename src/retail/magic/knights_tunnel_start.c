//! PSYQ=3.3 CC1=2.6.3
#include "knights_tunnel.h"

#define SET_GREY(c, level) (c).r = (c).g = (c).b = (level)

extern KnightTile g_MagicMistTile;
extern s32 g_MagicMistScroll;
extern ModelRenderDesc g_MagicTunnelGlow;
extern KnightScaleWork* g_MagicTunnelGlowWork;
extern ModelRenderDesc g_MagicTunnelCoreA;
extern ModelRenderDesc g_MagicTunnelCoreB;
extern KnightScaleWork* g_MagicTunnelCoreWork;
extern ModelRenderDesc* g_MagicTunnelCore;
extern ModelRenderDesc g_MagicPulse;
extern KnightSpinWork* g_MagicPulseWork;
extern s32 g_MagicPulseBall[];
extern s32 g_MagicPulseHalo[];
extern KnightTunnel g_MagicTunnelsA[2];
extern KnightTunnel g_MagicTunnelsB[2];
extern KnightTunnel g_MagicTunnelRays;
extern KnightTunnel g_MagicTunnelMist;
extern KnightTunnel g_MagicTunnelPulse;
extern KnightTunnelCore g_MagicCorePulse;
extern KnightTunnelCore g_MagicCoreLast;

SPRT* MagicAddSpriteTile(KnightTile* tile, u_long** ot, SPRT* prim);

// Three tiles side by side that scroll over the whole screen.
void MagicDrawTunnelMist(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t;

    if (frame < effect->u.time.fadeIn) {
        t = (frame << 12) / effect->u.time.fadeIn;
        SET_GREY(g_MagicMistTile.color, (t * 0x80) >> 12);
    } else if ((frame -= effect->u.time.fadeIn) < effect->u.time.hold) {
        SET_GREY(g_MagicMistTile.color, 0x80);
    } else if ((frame -= effect->u.time.hold) < effect->u.time.fadeOut) {
        t = (frame << 12) / effect->u.time.fadeOut;
        SET_GREY(g_MagicMistTile.color, 0x80 + ((-0x80 * t) >> 12));
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicMistTile.x = g_MagicMistScroll - 0x100;
    g_BattlePrim = MagicAddSpriteTile(&g_MagicMistTile, &g_cDb->ot[0xFFF], g_BattlePrim);
    g_MagicMistTile.x += 0x100;
    g_BattlePrim = MagicAddSpriteTile(&g_MagicMistTile, &g_cDb->ot[0xFFF], g_BattlePrim);
    g_MagicMistTile.x += 0x100;
    g_BattlePrim = MagicAddSpriteTile(&g_MagicMistTile, &g_cDb->ot[0xFFF], g_BattlePrim);
    if (!g_BattlePaused) {
        g_MagicMistScroll = (g_MagicMistScroll + 4) & 0xFF;
        effect->frame++;
    }
}

// Not started by any code.
void MagicDrawTunnelGlow(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t;

    if (frame < effect->u.time.fadeIn) {
        t = (frame << 12) / effect->u.time.fadeIn;
        g_MagicTunnelGlow.color = 0x1000 - t;
    } else if ((frame -= effect->u.time.fadeIn) < effect->u.time.hold) {
        g_MagicTunnelGlow.color = 0;
    } else if ((frame -= effect->u.time.hold) < effect->u.time.fadeOut) {
        t = (frame << 12) / effect->u.time.fadeOut;
        g_MagicTunnelGlow.color = t;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicTunnelGlowWork->mat = g_MagicView;
    g_MagicTunnelGlowWork->scale.vx = g_MagicTunnelGlowWork->scale.vy = g_MagicTunnelGlowWork->scale.vz = 0x300;
    ScaleMatrix(&g_MagicTunnelGlowWork->mat, &g_MagicTunnelGlowWork->scale);
    g_MagicTunnelGlowWork->mat.t[0] = 0;
    g_MagicTunnelGlowWork->mat.t[1] = TUNNEL_CENTER_Y;
    g_MagicTunnelGlowWork->mat.t[2] = TUNNEL_CENTER_Z;
    SetRotMatrix(&g_MagicTunnelGlowWork->mat);
    SetTransMatrix(&g_MagicTunnelGlowWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicTunnelGlow, &g_cDb->ot[0xFFE], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawTunnelCore(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;
    KnightTunnelCore* core = effect->core;
    s32 frame;
    s32 t;

    if (core->model == 0) {
        g_MagicTunnelCore = &g_MagicTunnelCoreA;
    } else {
        g_MagicTunnelCore = &g_MagicTunnelCoreB;
    }
    frame = effect->frame;
    if (frame < core->fadeIn) {
        t = (frame << 12) / core->fadeIn;
        g_MagicTunnelCore->color = 0x1000 - t;
    } else if ((frame -= core->fadeIn) < core->hold) {
        g_MagicTunnelCore->color = 0;
    } else if ((frame -= core->hold) < core->fadeOut) {
        t = (frame << 12) / core->fadeOut;
        g_MagicTunnelCore->color = t;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    RotMatrixYXZ(&core->rot, &g_MagicTunnelCoreWork->mat);
    g_MagicTunnelCoreWork->scale.vx = g_MagicTunnelCoreWork->scale.vy = g_MagicTunnelCoreWork->scale.vz = 0x300;
    ScaleMatrix(&g_MagicTunnelCoreWork->mat, &g_MagicTunnelCoreWork->scale);
    g_MagicTunnelCoreWork->mat.t[0] = effect->u.pos.vx;
    g_MagicTunnelCoreWork->mat.t[1] = effect->u.pos.vy;
    g_MagicTunnelCoreWork->mat.t[2] = effect->u.pos.vz;
    SetRotMatrix(&g_MagicTunnelCoreWork->mat);
    SetTransMatrix(&g_MagicTunnelCoreWork->mat);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(g_MagicTunnelCore, &g_cDb->ot[0xFFE], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        core->rot.vx += core->spin.vx;
        core->rot.vy += core->spin.vy;
        core->rot.vz += core->spin.vz;
        effect->frame++;
    }
}

// Of the pulse
#define PULSE_FADE_IN 36
#define PULSE_FRAMES 359
#define PULSE_FADE_OUT 30 // the last of these
#define PULSE_PERIOD 15

// A ball with a halo whose pulse gets stronger.
void MagicDrawTunnelPulse(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 t;
    s32 size;
    s32 pulse;

    if (frame < PULSE_FADE_IN) {
        t = (frame << 12) / PULSE_FADE_IN;
        g_MagicPulse.color = 0x1000 - t;
        size = 0x40;
    } else if ((frame -= PULSE_FADE_IN) < PULSE_FRAMES) {
        t = (frame << 12) / PULSE_FRAMES;
        size = 0x40 + ((0x10 * t) >> 12);
        pulse = -0x800 + ((0x1800 * ((rsin(((frame % PULSE_PERIOD) << 12) / PULSE_PERIOD) + 0x1000) / 2)) >> 12);
        size = (size * (0x1000 + ((pulse * t) >> 12))) >> 12;
        if (frame < PULSE_FRAMES - PULSE_FADE_OUT) {
            g_MagicPulse.color = 0;
        } else {
            t = ((frame - (PULSE_FRAMES - PULSE_FADE_OUT)) << 12) / PULSE_FADE_OUT;
            g_MagicPulse.color = t;
        }
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicPulseWork->rot.vx = effect->frame * 0x80;
    g_MagicPulseWork->rot.vy = effect->frame * 0x40;
    g_MagicPulseWork->rot.vz = effect->frame * 0x20;
    RotMatrixYXZ(&g_MagicPulseWork->rot, &g_MagicPulseWork->mat);
    g_MagicPulseWork->mat.t[0] = 0;
    g_MagicPulseWork->mat.t[1] = TUNNEL_CENTER_Y;
    g_MagicPulseWork->mat.t[2] = TUNNEL_CENTER_Z;
    g_MagicPulseWork->scale.vx = g_MagicPulseWork->scale.vy = g_MagicPulseWork->scale.vz = size;
    ScaleMatrix(&g_MagicPulseWork->mat, &g_MagicPulseWork->scale);
    SetRotMatrix(&g_MagicPulseWork->mat);
    SetTransMatrix(&g_MagicPulseWork->mat);
    SetFarColor(0, 0, 0);
    g_MagicPulse.model = g_MagicPulseBall;
    g_BattlePrim = BattleModelAddPrims(&g_MagicPulse, &g_cDb->ot[0xFFD], 0, g_BattlePrim);
    g_MagicPulseWork->rot.vx = g_MagicPulseWork->rot.vy = g_MagicPulseWork->rot.vz = 0;
    RotMatrixYXZ(&g_MagicPulseWork->rot, &g_MagicPulseWork->mat);
    ScaleMatrix(&g_MagicPulseWork->mat, &g_MagicPulseWork->scale);
    SetRotMatrix(&g_MagicPulseWork->mat);
    g_MagicPulse.model = g_MagicPulseHalo;
    g_BattlePrim = BattleModelAddPrims(&g_MagicPulse, &g_cDb->ot[0xFFC], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicStartTunnelA(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;

    MagicSpawnTunnel(&g_MagicTunnelsA[0]);
    MagicSpawnTunnel(&g_MagicTunnelsA[1]);
    effect->startFrame = EFFECT_DONE;
}

void MagicStartTunnelB(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;

    MagicSpawnTunnel(&g_MagicTunnelsB[0]);
    MagicSpawnTunnel(&g_MagicTunnelsB[1]);
    effect->startFrame = EFFECT_DONE;
}

void MagicStartTunnelRays(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;

    MagicSpawnTunnel(&g_MagicTunnelRays);
    BattleEffectRegister(MagicEmitInwardRays);
    effect->startFrame = EFFECT_DONE;
}

#define MIST_FADE_IN 37

void MagicStartTunnelMist(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;
    KnightTunnelEffect* mist;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            mist = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTunnelMist)];
            mist->u.time.fadeIn = MIST_FADE_IN;
            mist->u.time.hold = 115;
            mist->u.time.fadeOut = 108;
        } else if (effect->frame == MIST_FADE_IN) {
            MagicSpawnTunnel(&g_MagicTunnelMist);
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}

#define SPAWN_CORE(desc)                                                                                               \
    core = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawTunnelCore)];                                            \
    core->core = &desc;                                                                                                \
    core->u.pos.vx = 0;                                                                                                \
    core->u.pos.vy = TUNNEL_CENTER_Y;                                                                                  \
    core->u.pos.vz = TUNNEL_CENTER_Z


void MagicStartTunnelPulse(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;
    KnightTunnelEffect* core;

    BattleEffectRegister(MagicDrawTunnelPulse);
    MagicSpawnTunnel(&g_MagicTunnelPulse);
    SPAWN_CORE(g_MagicCorePulse);
    effect->startFrame = EFFECT_DONE;
}

void MagicStartTunnelCore(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;
    KnightTunnelEffect* core;

    SPAWN_CORE(g_MagicCoreLast);
    effect->startFrame = EFFECT_DONE;
}

void MagicStartOutwardRays(void) {
    KnightTunnelEffect* effect = CURRENT_EFFECT;

    BattleEffectRegister(MagicEmitOutwardRays);
    effect->startFrame = EFFECT_DONE;
}
