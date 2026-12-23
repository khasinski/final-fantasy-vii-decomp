//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define FALL_FRAMES 30
#define FALL_HEIGHT 50

extern s32 g_WorldFallStep;
extern s32 g_WorldFallFrames;

void WmSetActorPos(WorldActor* actor, VECTOR* position);

// Moves the player. Near a bridge or a beach the height changes step by step, at a growing speed
void WorldPlayerSetPosition(VECTOR* position) {
    s32 terrain;
    s32 height;
    s32 fell;
    s32 landed;

    terrain = WmGetPcEntityTerrainId();
    WmSetActorPos(g_WorldPlayer, position);
    if (terrain == 1 || terrain == 25) {
        g_WorldFallFrames = FALL_FRAMES;
    } else if (terrain == 2 || terrain == 12) {
        g_WorldFallFrames = 0;
    }
    if (!(g_WorldPlayer->flags & ACTOR_DISABLED) && g_WorldFallFrames) {
        g_WorldFallFrames -= g_WorldPlayer->flags & ACTOR_MOVED;
        if (g_WorldFallStep) {
            fell = g_WorldPlayer->pos.vy > g_WorldPlayer->previous.vy;
            if (g_WorldFallStep > 0 ? (landed = g_WorldPlayer->pos.vy <= g_WorldPlayer->previous.vy) != 0 : fell) {
                g_WorldFallStep = 0;
                g_WorldPlayer->pos.vy = g_WorldPlayer->previous.vy;
            } else if (g_WorldPlayer->flags & ACTOR_MOVED) {
                if (g_WorldPlayer->pos.vy > g_WorldPlayer->previous.vy) {
                    if (g_WorldFallStep < g_WorldPlayer->pos.vy - g_WorldPlayer->previous.vy) {
                        g_WorldPlayer->pos.vy = g_WorldPlayer->previous.vy + g_WorldFallStep;
                        g_WorldFallStep *= 2;
                    } else {
                        g_WorldFallStep = 0;
                    }
                } else if (g_WorldPlayer->pos.vy - g_WorldPlayer->previous.vy < g_WorldFallStep) {
                    g_WorldPlayer->pos.vy = g_WorldPlayer->previous.vy + g_WorldFallStep;
                    g_WorldFallStep *= 2;
                } else {
                    g_WorldFallStep = 0;
                }
            } else {
                g_WorldPlayer->pos.vy = g_WorldPlayer->previous.vy;
            }
        } else {
            height = g_WorldPlayer->pos.vy - g_WorldPlayer->previous.vy;
            if (height < -FALL_HEIGHT) {
                g_WorldPlayer->pos.vy = g_WorldPlayer->previous.vy;
                g_WorldFallStep = -1;
            } else if (height > FALL_HEIGHT) {
                g_WorldPlayer->pos.vy = g_WorldPlayer->previous.vy;
                g_WorldFallStep = 1;
            }
        }
    } else {
        g_WorldFallStep = 0;
        g_WorldFallFrames = 0;
    }
}

// The world has no edges, so the distance is the shorter way around
