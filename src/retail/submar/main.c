//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"
#include "gte.h"

#ifdef RETAIL_JP
#define SUB_RUNNING g_SubRunning // USA leaves the loop with break
#else
#define SUB_RUNNING 1
#endif

#define PAD_FIRE 0x0020
#define PAD_SELECT 0x0100
#define PAD_START 0x0800
#define PAD_RIGHT 0x2000
#define PAD_LEFT 0x8000

// Lays the mines of the level and gets everything ready that explodes.
static inline void SubInitMines(void) {
    if (g_SubMineCount > SUB_MINES) {
        g_SubMineCount = SUB_MINES;
    }
    SubPlaceMines(g_SubMineCount);
    SubInitTorpedoes();
    SubInitMinePrims(g_SubMineCount);
}

// The battle of the submarines from the loading to the result: 1 when it was won.
u16 SubMain(u8 mission) {
    s32 now;
    s32 delta;
    s32 end;

    SetDispMask(0);
    if (mission >= 6) {
        g_SubMission = 5;
    } else {
        g_SubMission = mission;
    }
    g_SubResult = 0;
    g_SubPause = 0;
#ifdef RETAIL_JP
    g_SubRunning = 1;
#endif
    SubLoadTextures();
    SubLoadSoundBank(g_SubMission);
    if (g_SubMission == 0) {
        g_AkaoCmd.opcode = 0xC2;
        g_AkaoCmd.params[0] = 0x3FC;
        g_AkaoCmd.params[1] = 0x7E;
        g_AkaoCmd.params[2] = 1;
        AkaoExec();
        g_AkaoCmd.opcode = 0x10;
        g_AkaoCmd.params[0] = (s32)g_SubSoundBuffer0;
        AkaoExec();
    } else {
        g_AkaoCmd.opcode = 0x10;
        g_AkaoCmd.params[0] = (s32)g_SubSoundBuffer1;
        AkaoExec();
    }

    // One block: loads the level, puts everything in its place and starts the clock, before the first picture.
    do {
        SubInitDraw();
        SubLoadLevel(g_SubMission);
        SubStartPlayer(&g_SubPlayerStart);
        SubInitHud();
        g_SubBuffer = 0;
        SubInitMapCells();
        SubInitMines();
        PutDispEnv(&g_SubDispEnvs[g_SubBuffer]);
        PutDrawEnv(&g_SubDrawEnvs[g_SubBuffer]);
        ClearOTagR(g_SubOt[g_SubBuffer], SUB_OT_LENGTH);
        SubMovePlayer();
#ifndef RETAIL_JP
        SubProbePlayer();
#endif
        SubUpdateView();
        SubAimEnemies();
        SubUpdateEnemies();
        g_SubMarkerPrims[g_SubBuffer][0].tag = 0xFFFFFF;
        SubUpdateHud();
        g_SubEnemiesFire = 0;
        g_SubTimer.last = g_SubTimer.start = VSync(-1);
        g_SubTimer.limit = g_SubTimeLimit;
        g_SubTimer.endLeft = g_SubMission != 0 ? 1200 : 900;
    } while (0);

    while (SUB_RUNNING) {
        DrawOTag(&g_SubOt[g_SubBuffer][g_SubOtFar]);
        DrawOTag((u_long*)g_SubMarkerPrims[g_SubBuffer]);
        DrawOTag(g_SubAlertOt);
        DrawOTag(g_SubHudOt);
        g_SubBuffer = (g_SubBuffer ^ 1) & 1;
        ClearOTagR(g_SubOt[g_SubBuffer], SUB_OT_LENGTH);
        SubReadPads();
#ifndef RETAIL_JP
        if (g_SubPause & SUB_FINISHED) {
            g_SubPadLast = 0;
            g_SubPadRepeated = 0;
            g_SubPadHeld = 0;
            g_SubPadPressed = 0;
        }
#endif
        if (!(g_SubPause & SUB_FINISHED)) {
            s32 ping;

            ping = 0;
            if (!(g_SubPause & SUB_PAUSED)) {
                ping = g_SubSonarOn == 0;
            }
            if (!g_SubSonarAuto && !(g_SubPadHeld & PAD_FIRE)) {
                ping = 0;
            }
            if (ping) {
                g_SubSonarOn = 1;
                g_AkaoCmd.opcode = 0x28;
                g_AkaoCmd.params[0] = 0x40;
                g_AkaoCmd.params[1] = 0x195;
                AkaoExec();
                g_SubWaveFrame = 16;
            }
#ifdef RETAIL_JP
        }
        if (!(g_SubPause & SUB_FINISHED)) {
#endif
            if (g_SubPadPressed & PAD_START) {
                s32 sound;
                s32 message;
                s32 paused;

                message = 4;
                sound = 0x99;
                g_SubPause ^= SUB_PAUSED;
                paused = g_SubPause & SUB_PAUSED;
                if (!paused) {
                    sound = 0x98;
                    message = 0;
                }
                SubSetHudLayer(15, paused);
                SubShowMessage(message);
                g_AkaoCmd.opcode = sound;
                AkaoExec();
                g_SubPause &= ~(SUB_ASK_QUIT | SUB_QUIT_YES);
            }
        }

        // SELECT in the pause asks whether to give up, but not in the story.
        if (g_SubMission != 0 && (g_SubPause & SUB_PAUSED) && (g_SubPadPressed & PAD_SELECT)) {
            s32 layer;
            s32 message;

            layer = 0;
            g_SubPause = (g_SubPause ^ SUB_ASK_QUIT) & ~SUB_QUIT_YES;
            SubMarkQuitChoice(0);
            message = 5;
            if (!(g_SubPause & SUB_ASK_QUIT)) {
                layer = 1;
                message = 4;
            }
            SubSetHudLayer(15, layer);
            SubShowMessage(message);
        }
        if ((g_SubPause & (SUB_PAUSED | SUB_ASK_QUIT)) == (SUB_PAUSED | SUB_ASK_QUIT) &&
            (g_SubPadPressed & (PAD_LEFT | PAD_RIGHT | PAD_FIRE))) {
            g_AkaoCmd.opcode = 0x30;
            g_AkaoCmd.params[0] = 1;
            AkaoExec();
            if (g_SubPadPressed & PAD_LEFT) {
                g_SubPause |= SUB_QUIT_YES;
            } else if (g_SubPadPressed & PAD_RIGHT) {
                g_SubPause &= ~SUB_QUIT_YES;
            } else if (g_SubPadPressed & PAD_FIRE) {
                if (g_SubPause & SUB_QUIT_YES) {
                    g_SubEnd = SUB_END_QUIT;
#ifdef RETAIL_JP
                    g_SubRunning = 0;
#endif
                    break;
                }
                g_SubPause &= ~(SUB_ASK_QUIT | SUB_QUIT_YES);
                SubSetHudLayer(15, 1);
                SubShowMessage(4);
            }
            SubMarkQuitChoice(g_SubPause & SUB_QUIT_YES);
        }

        if (!(g_SubPause & SUB_PAUSED)) {
            SubControlPlayer();
        }
        SubUpdateView();
        gte_SetGeomScreen(g_SubFov);
        SubDrawPlayerDepth();
        g_SubDrawPos.vx = g_SubPlayer.pos.vx >> 12;
        g_SubDrawPos.vy = g_SubPlayer.pos.vy >> 12;
        g_SubDrawPos.vz = g_SubPlayer.pos.vz >> 12;
        g_SubDrawRot.vx = g_SubPlayer.rot.vx;
        g_SubDrawRot.vy = g_SubPlayer.rot.vy;
        g_SubDrawRot.vz = g_SubPlayer.rot.vz;
        SubDrawModel(g_SubPlayerPrims[g_SubBuffer], g_SubPlayer.model);
        if (!(g_SubPause & (SUB_PAUSED | SUB_FINISHED))) {
            SubMovePlayer();
#ifndef RETAIL_JP
            SubProbePlayer();
#endif
        }
        gte_SetRotMatrix(&g_SubViewMatrix);
        gte_SetTransMatrix(&g_SubViewMatrix);
        if (!(g_SubPause & SUB_PAUSED)) {
            SubUpdateFloor();
        }
        SubDrawFloor();
        SubDrawMines();
        SubAimEnemies();
        gte_SetRotMatrix(&g_SubViewMatrix);
        gte_SetTransMatrix(&g_SubViewMatrix);
        if (!(g_SubPause & (SUB_PAUSED | SUB_FINISHED))) {
            SubUpdateEnemies();
        }
        SubUpdateLock();
        SubDrawDepthLines();
        SubDrawEnemies();
        g_SubMarkerPrims[g_SubBuffer][0].tag = 0xFFFFFF;
        if (!(g_SubPause & SUB_FINISHED)) {
            SubDrawMarkers();
        }
        if (!(g_SubPause & (SUB_PAUSED | SUB_FINISHED))) {
            SubUpdateTorpedoes();
        }
        SubDrawTrails();
        SubDrawSea();
        SubTrimOt();
        if (!(g_SubPause & SUB_PAUSED)) {
            SubUpdateShake();
        }
        g_SubScreen.shakenX = g_SubShake.x;
        g_SubScreen.shakenY = g_SubShake.y;
        g_SubDrawEnvs[g_SubBuffer].ofs[0] = g_SubScreen.x[g_SubBuffer] + g_SubScreen.shakenX;
        g_SubDrawEnvs[g_SubBuffer].ofs[1] = g_SubScreen.y[g_SubBuffer] + g_SubScreen.shakenY;
        if (!(g_SubPause & SUB_PAUSED)) {
            if (!(g_SubPause & SUB_FINISHED)) {
                SubUpdateTorpedoSound();
                SubUpdateEnemySound();
            }
            SubUpdateHud();
        }
        ClearOTag(g_SubAlertOt, 8);
        if (!(g_SubPause & SUB_FINISHED)) {
            SubUpdateAlertPrims();
        }

        // The music of the battle starts after 17 seconds.
        if (g_SubMission == 0) {
            if (g_SubTimer.seconds == 16) {
                g_AkaoCmd.opcode = 0xC1;
                g_AkaoCmd.params[0] = 30;
                g_AkaoCmd.params[1] = 1;
                AkaoExec();
            }
            if (g_SubTimer.seconds == 17) {
                g_AkaoCmd.opcode = 0x10;
                g_AkaoCmd.params[0] = (s32)g_SubSoundBuffer1;
                AkaoExec();
            }
        }
        if (!(g_SubPause & SUB_FINISHED) && g_SubTimer.seconds >= 18) {
            g_AkaoCmd.opcode = 0xC1;
            g_AkaoCmd.params[0] = 8;
            g_AkaoCmd.params[1] = g_SubAlertVolume;
            AkaoExec();
        }
        if (g_SubTimer.seconds == 17) {
            g_SubEnemiesFire = 1;
        }
        if ((u32)g_SubTimer.elapsed < 240) {
            u32 layer = g_SubTimer.elapsed / 16;

            if (layer < 14) {
                SubSetHudLayer(layer, 1);
            }
        }

        if (DrawSync(1) != 0) {
            DrawSync(0);
        }
        VSync(2);
        PutDispEnv(&g_SubDispEnvs[g_SubBuffer]);
        PutDrawEnv(&g_SubDrawEnvs[g_SubBuffer]);
        SetDispMask(1);

        delta = VSync(-1);
        now = delta;
        g_SubTimer.now = delta;
        delta -= g_SubTimer.last;
        if (g_SubPause & SUB_PAUSED) {
            delta = 0;
        }
        g_SubTimer.delta = delta;
        g_SubTimer.elapsed += delta;
#ifndef RETAIL_JP
        if (!(g_SubPause & SUB_FINISHED))
#endif
        {
            g_SubTimer.left = g_SubTimer.limit - g_SubTimer.elapsed;
        }
        g_SubTimer.last = now;
        g_SubTimer.seconds = g_SubTimer.elapsed / 60;
        g_SubTimer.minutes = g_SubTimer.elapsed / 3600;

        if (!(g_SubPause & SUB_FINISHED)) {
            end = 0;
            if (g_SubMission == 0) {
                if (g_SubPlayer.hp <= 0) {
                    end = SUB_END_DEAD;
                }
                if (g_SubTimer.limit < g_SubTimer.elapsed) {
                    end = SUB_END_TIME;
                }
                if (!(g_SubEnemies[0].flags & SUB_ENEMY_PRESENT)) {
                    end = SUB_END_WON;
                }
                if (g_SubEnemySunk + g_SubEnemySinking >= g_SubEnemyTotal) {
                    end = SUB_END_WON;
                }
                if (g_SubEnemySunk >= g_SubEnemyTotal) {
                    end = SUB_END_WON;
                }
            } else {
                if (g_SubPlayer.hp <= 0) {
                    end = SUB_END_DEAD;
                }
                if (g_SubTimer.limit < g_SubTimer.elapsed) {
                    end = SUB_END_TIME;
                }
                if (g_SubEnemySunk + g_SubEnemySinking >= g_SubEnemyTotal) {
                    end = SUB_END_WON;
                }
            }
            g_SubEnd = end;
            if (end == SUB_END_WON) {
                g_SubTimeBonus = g_SubTimer.left;
            } else {
                g_SubTimeBonus = 0;
            }
            switch (end) {
                case SUB_END_DEAD:
                    g_SubShake.growth = -16;
                    g_SubShake.size += g_SubShake.startSize * 2;
                case SUB_END_TIME:
                    g_SubFadeRed = 0;
                    SubSetHudLayer(19, 1);
                case SUB_END_WON:
                    SubShowMessage(end);
                    SubStartEndCamera();
                    g_SubEnemiesFire = 0;
                    g_SubSeaBlend = 1;
                    g_AkaoCmd.opcode = 0xB9;
                    g_AkaoCmd.params[0] = 300;
                    g_AkaoCmd.params[1] = 0;
                    AkaoExec();
                    g_AkaoCmd.opcode = 0xC1;
                    g_AkaoCmd.params[0] = 300;
                    g_AkaoCmd.params[1] = 0;
                    AkaoExec();
                    g_SubPause |= SUB_FINISHED;
                    break;
            }
        } else {
            s32 shade;

            g_SubTimer.endLeft -= delta;
#ifdef RETAIL_JP
            if (g_SubTimer.endLeft <= 0) {
                g_SubRunning = 0;
            }
#endif
            if (g_SubMission == 0) {
                if (g_SubEnd == SUB_END_TIME && g_SubTimer.endLeft <= 450) {
                    SubShowMessage(2);
                }
            } else {
                if (g_SubTimer.endLeft <= 600) {
                    SubSetSunkCount();
                    SubShowMessage(7);
                }
                if (g_SubTimer.endLeft <= 450) {
                    SubUpdateScoreHud();
                    SubShowSecondMessage(6);
                }
            }
            if (g_SubMission != 0) {
                shade = 1200 - g_SubTimer.endLeft;
                shade /= 15;
            } else {
                shade = 900 - g_SubTimer.endLeft;
                shade = shade * 80 / 900;
            }
            g_SubFadeRed = shade;
            g_SubFadeX = -160 - g_SubScreen.shakenX;
            g_SubFadeY = -150 - g_SubScreen.shakenY;
#ifndef RETAIL_JP
            if (g_SubTimer.endLeft <= 0) {
                break;
            }
#endif
        }
    }

    SetDispMask(0);
    if (g_SubEnd == SUB_END_QUIT) {
        VSync(30);
        g_AkaoCmd.opcode = 0xB8;
        g_AkaoCmd.params[0] = 0;
        AkaoExec();
        g_AkaoCmd.opcode = 0xC0;
        g_AkaoCmd.params[0] = 0;
        AkaoExec();
        g_AkaoCmd.opcode = 0x98;
        AkaoExec();
        VSync(30);
    }
    g_AkaoCmd.opcode = 0xF1;
    AkaoExec();
    g_AkaoCmd.opcode = 0xF0;
    AkaoExec();
    g_AkaoCmd.opcode = 0xB8;
    g_AkaoCmd.params[0] = 0x7F;
    AkaoExec();
    g_AkaoCmd.opcode = 0xBA;
    g_AkaoCmd.params[0] = 0x40;
    AkaoExec();
    g_AkaoCmd.opcode = 0xC0;
    g_AkaoCmd.params[0] = 0x7F;
    AkaoExec();
    VSync(15);
    if (g_SubMission == 0) {
        if (g_SubEnd == SUB_END_WON) {
            g_SubResult = 1;
        } else {
            g_SubResult = 0;
        }
    } else {
        if (g_SubEnd == SUB_END_WON) {
            g_SubResult = 1;
        } else {
            g_SubResult = 0;
        }
    }
    return g_SubResult;
}
