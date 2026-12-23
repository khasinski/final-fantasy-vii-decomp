//! PSYQ=3.3 CC1=2.6.3 COMM=true
#ifndef RETAIL_JP
#include <libetc.h>
#include "field_retail.h"

// Unlike the demos, the camera keeps the place of the player on the screen for the script commands.

extern s32 g_PlayerScreenDepth;
extern DVECTOR g_FieldPlayerScreenPos;

void FieldBGClampPos(SVECTOR* pos);
void FieldCalcPointOnLine(FieldTriggers* triggers, SVECTOR* pos);

void FieldBGUpdateDrawenv(FieldRenderData* renderData) {
    SVECTOR pos;
    SVECTOR screenPos;
    s16 layer2ParallaxScrollX;
    s16 layer2ParallaxScrollY;
    s16 layer3ParallaxScrollX;
    s16 layer3ParallaxScrollY;

    g_FieldTriggers->layer2ScrollPhaseX += g_FieldState.layer2ScrollXSpeed;
    g_FieldTriggers->layer2ScrollPhaseY += g_FieldState.layer2ScrollYSpeed;
    g_FieldTriggers->layer2ScrollPhaseX %= g_FieldTriggers->layer2AnimWidth * 16;
    g_FieldTriggers->layer2ScrollPhaseY %= g_FieldTriggers->layer2AnimHeight * 16;
    g_FieldTriggers->layer3ScrollPhaseX += g_FieldState.layer3ScrollXSpeed;
    g_FieldTriggers->layer3ScrollPhaseY += g_FieldState.layer3ScrollYSpeed;
    g_FieldTriggers->layer3ScrollPhaseX %= g_FieldTriggers->layer3AnimWidth * 16;
    g_FieldTriggers->layer3ScrollPhaseY %= g_FieldTriggers->layer3AnimHeight * 16;
    SetGeomScreen(g_FieldCamera->zoom);
    if (!g_FieldMovieJustStarted || g_FieldState.backgroundMovieEnabled) {
        if (!g_CameraScrollEnabled) {
            switch (g_FieldState.viewOffsetMode) {
            case OMODE_INSTANT:
                break;
            case OMODE_LINEAR:
                g_FieldState.viewOffset =
                    (u8)FieldCalcLinearStep(g_FieldState.viewOffsetStart, g_FieldState.viewOffsetTarget,
                                            g_FieldState.viewOffsetNumSteps, g_FieldState.viewOffsetCurrentStep);
                if (g_FieldState.viewOffsetCurrentStep == g_FieldState.viewOffsetNumSteps) {
                    g_FieldState.viewOffsetMode = OMODE_DONE;
                } else {
                    g_FieldState.viewOffsetCurrentStep++;
                }
                break;
            case OMODE_SMOOTH:
                g_FieldState.viewOffset =
                    (u8)FieldCalcEaseInOut(g_FieldState.viewOffsetStart, g_FieldState.viewOffsetTarget,
                                           g_FieldState.viewOffsetNumSteps, g_FieldState.viewOffsetCurrentStep);
                if (g_FieldState.viewOffsetCurrentStep == g_FieldState.viewOffsetNumSteps) {
                    g_FieldState.viewOffsetMode = OMODE_DONE;
                } else {
                    g_FieldState.viewOffsetCurrentStep++;
                }
                break;
            }
            pos.vx = (g_FieldEntity[g_PlayerModelId].PosX >> 12) + g_FieldEntity[g_PlayerModelId].OffsetX;
            pos.vy = (g_FieldEntity[g_PlayerModelId].PosY >> 12) + g_FieldEntity[g_PlayerModelId].OffsetY;
            pos.vz = (g_FieldEntity[g_PlayerModelId].PosZ >> 12) + g_FieldEntity[g_PlayerModelId].OffsetZ +
                     ((g_FieldState.currentFieldScale * 128) >> 9);
            FieldCalcWorldToScreenPos(&pos, &screenPos);
            g_PosCursorX = screenPos.vx + g_CameraCenterX;
            g_PosCursorY = screenPos.vy + g_CameraCenterY;
            pos.vx = g_FieldEntity[g_PlayerModelId].PosX >> 12;
            pos.vy = g_FieldEntity[g_PlayerModelId].PosY >> 12;
            pos.vz = (g_FieldEntity[g_PlayerModelId].PosZ >> 12) + g_FieldState.viewOffset;
            g_PlayerScreenDepth = FieldCalcWorldToScreenPos(&pos, &screenPos);
            g_FieldPlayerScreenPos.vx = screenPos.vx;
            g_FieldPlayerScreenPos.vy = screenPos.vy;
            FieldBGClampPos(&screenPos);
            FieldCalcPointOnLine(g_FieldTriggers, &screenPos);
            g_PosCursorX -= screenPos.vx;
            g_PosCursorY -= screenPos.vy;
            layer2ParallaxScrollX = ((screenPos.vx * g_FieldTriggers->layer2ParallaxFactorX) >> 8) +
                                    (g_FieldTriggers->layer2ScrollPhaseX >> 4);
            layer2ParallaxScrollY = ((screenPos.vy * g_FieldTriggers->layer2ParallaxFactorY) >> 8) +
                                    (g_FieldTriggers->layer2ScrollPhaseY >> 4);
            layer2ParallaxScrollX %= g_FieldTriggers->layer2AnimWidth;
            layer2ParallaxScrollY %= g_FieldTriggers->layer2AnimHeight;
            layer3ParallaxScrollX = ((screenPos.vx * g_FieldTriggers->layer3ParallaxFactorX) >> 8) +
                                    (g_FieldTriggers->layer3ScrollPhaseX >> 4);
            layer3ParallaxScrollY = ((screenPos.vy * g_FieldTriggers->layer3ParallaxFactorY) >> 8) +
                                    (g_FieldTriggers->layer3ScrollPhaseY >> 4);
            layer3ParallaxScrollX %= g_FieldTriggers->layer3AnimWidth;
            layer3ParallaxScrollY %= g_FieldTriggers->layer3AnimHeight;
            if (renderData == g_FieldRenderData) {
                g_SceneDrawEnvs[0].ofs[0] = g_CameraCenterX - screenPos.vx + g_FieldState.shakeX.currentOffset;
                g_SceneDrawEnvs[0].ofs[1] = g_CameraCenterY - screenPos.vy + g_FieldState.shakeY.currentOffset;
                SetDrawEnv(&renderData->sceneDrenv, &g_SceneDrawEnvs[0]);
                g_BgLayer3EndEnvs[0].ofs[0] = g_CameraCenterX - screenPos.vx + g_FieldState.shakeX.currentOffset;
                g_BgLayer3EndEnvs[0].ofs[1] = g_CameraCenterY - screenPos.vy + g_FieldState.shakeY.currentOffset;
                SetDrawEnv(&renderData->bgDrenv3E, &g_BgLayer3EndEnvs[0]);
                g_BgLayer4EndEnvs[0].ofs[0] = g_CameraCenterX - screenPos.vx + g_FieldState.shakeX.currentOffset;
                g_BgLayer4EndEnvs[0].ofs[1] = g_CameraCenterY - screenPos.vy + g_FieldState.shakeY.currentOffset;
                SetDrawEnv(&renderData->bgDrenv4E, &g_BgLayer4EndEnvs[0]);
                g_BgLayer3StartEnvs[0].ofs[0] =
                    g_CameraCenterX - layer2ParallaxScrollX + g_FieldState.shakeX.currentOffset;
                g_BgLayer3StartEnvs[0].ofs[1] =
                    g_CameraCenterY - layer2ParallaxScrollY + g_FieldState.shakeY.currentOffset;
                SetDrawEnv(&renderData->bgDrenv3S, &g_BgLayer3StartEnvs[0]);
                g_BgLayer4StartEnvs[0].ofs[0] =
                    g_CameraCenterX - layer3ParallaxScrollX + g_FieldState.shakeX.currentOffset;
                g_BgLayer4StartEnvs[0].ofs[1] =
                    g_CameraCenterY - layer3ParallaxScrollY + g_FieldState.shakeY.currentOffset;
                SetDrawEnv(&renderData->bgDrenv4S, &g_BgLayer4StartEnvs[0]);
            } else {
                g_SceneDrawEnvs[1].ofs[0] = g_CameraCenterX - screenPos.vx + g_FieldState.shakeX.currentOffset;
                g_SceneDrawEnvs[1].ofs[1] = g_CameraCenterY - screenPos.vy + g_FieldState.shakeY.currentOffset + 232;
                SetDrawEnv(&g_FieldRenderData[1].sceneDrenv, &g_SceneDrawEnvs[1]);
                g_BgLayer3EndEnvs[1].ofs[0] = g_CameraCenterX - screenPos.vx + g_FieldState.shakeX.currentOffset;
                g_BgLayer3EndEnvs[1].ofs[1] = g_CameraCenterY - screenPos.vy + g_FieldState.shakeY.currentOffset + 232;
                SetDrawEnv(&g_FieldRenderData[1].bgDrenv3E, &g_BgLayer3EndEnvs[1]);
                g_BgLayer4EndEnvs[1].ofs[0] = g_CameraCenterX - screenPos.vx + g_FieldState.shakeX.currentOffset;
                g_BgLayer4EndEnvs[1].ofs[1] = g_CameraCenterY - screenPos.vy + g_FieldState.shakeY.currentOffset + 232;
                SetDrawEnv(&g_FieldRenderData[1].bgDrenv4E, &g_BgLayer4EndEnvs[1]);
                g_BgLayer3StartEnvs[1].ofs[0] =
                    g_CameraCenterX - layer2ParallaxScrollX + g_FieldState.shakeX.currentOffset;
                g_BgLayer3StartEnvs[1].ofs[1] =
                    g_CameraCenterY - layer2ParallaxScrollY + g_FieldState.shakeY.currentOffset + 232;
                SetDrawEnv(&g_FieldRenderData[1].bgDrenv3S, &g_BgLayer3StartEnvs[1]);
                g_BgLayer4StartEnvs[1].ofs[0] =
                    g_CameraCenterX - layer3ParallaxScrollX + g_FieldState.shakeX.currentOffset;
                g_BgLayer4StartEnvs[1].ofs[1] =
                    g_CameraCenterY - layer3ParallaxScrollY + g_FieldState.shakeY.currentOffset + 232;
                SetDrawEnv(&g_FieldRenderData[1].bgDrenv4S, &g_BgLayer4StartEnvs[1]);
            }
            g_CameraScrollX = -screenPos.vx;
            g_CameraScrollY = -screenPos.vy;
            g_FieldBgSourceOffsets.layer01.vx =
                screenPos.vx + 320 - g_CameraCenterX - g_FieldState.shakeX.currentOffset;
            g_FieldBgSourceOffsets.layer01.vy =
                screenPos.vy + 232 - g_CameraCenterY - g_FieldState.shakeY.currentOffset;
            g_FieldBgSourceOffsets.layer2.vx =
                layer2ParallaxScrollX + 320 - g_CameraCenterX - g_FieldState.shakeX.currentOffset;
            g_FieldBgSourceOffsets.layer2.vy =
                layer2ParallaxScrollY + 232 - g_CameraCenterY - g_FieldState.shakeY.currentOffset;
            g_FieldBgSourceOffsets.layer3.vx =
                layer3ParallaxScrollX + 320 - g_CameraCenterX - g_FieldState.shakeX.currentOffset;
            g_FieldBgSourceOffsets.layer3.vy =
                layer3ParallaxScrollY + 232 - g_CameraCenterY - g_FieldState.shakeY.currentOffset;
            return;
        }
        layer2ParallaxScrollX = ((-g_CameraScrollX * g_FieldTriggers->layer2ParallaxFactorX) >> 8) +
                                (g_FieldTriggers->layer2ScrollPhaseX >> 4);
        layer2ParallaxScrollY = ((-g_CameraScrollY * g_FieldTriggers->layer2ParallaxFactorY) >> 8) +
                                (g_FieldTriggers->layer2ScrollPhaseY >> 4);
        layer2ParallaxScrollX %= g_FieldTriggers->layer2AnimWidth;
        layer2ParallaxScrollY %= g_FieldTriggers->layer2AnimHeight;
        layer3ParallaxScrollX = ((-g_CameraScrollX * g_FieldTriggers->layer3ParallaxFactorX) >> 8) +
                                (g_FieldTriggers->layer3ScrollPhaseX >> 4);
        layer3ParallaxScrollY = ((-g_CameraScrollY * g_FieldTriggers->layer3ParallaxFactorY) >> 8) +
                                (g_FieldTriggers->layer3ScrollPhaseY >> 4);
        layer3ParallaxScrollX %= g_FieldTriggers->layer3AnimWidth;
        layer3ParallaxScrollY %= g_FieldTriggers->layer3AnimHeight;
        if (renderData == g_FieldRenderData) {
            g_SceneDrawEnvs[0].ofs[0] =
                g_CameraCenterX - g_FieldCamera->offset.vx + g_CameraScrollX + g_FieldState.shakeX.currentOffset;
            g_SceneDrawEnvs[0].ofs[1] =
                g_CameraCenterY + g_FieldCamera->offset.vy + g_CameraScrollY + g_FieldState.shakeY.currentOffset;
            SetDrawEnv(&renderData->sceneDrenv, &g_SceneDrawEnvs[0]);
            g_BgLayer3EndEnvs[0].ofs[0] =
                g_CameraCenterX - g_FieldCamera->offset.vx + g_CameraScrollX + g_FieldState.shakeX.currentOffset;
            g_BgLayer3EndEnvs[0].ofs[1] =
                g_CameraCenterY + g_FieldCamera->offset.vy + g_CameraScrollY + g_FieldState.shakeY.currentOffset;
            SetDrawEnv(&renderData->bgDrenv3E, &g_BgLayer3EndEnvs[0]);
            g_BgLayer4EndEnvs[0].ofs[0] =
                g_CameraCenterX - g_FieldCamera->offset.vx + g_CameraScrollX + g_FieldState.shakeX.currentOffset;
            g_BgLayer4EndEnvs[0].ofs[1] =
                g_CameraCenterY + g_FieldCamera->offset.vy + g_CameraScrollY + g_FieldState.shakeY.currentOffset;
            SetDrawEnv(&renderData->bgDrenv4E, &g_BgLayer4EndEnvs[0]);
            g_BgLayer3StartEnvs[0].ofs[0] =
                g_CameraCenterX - g_FieldCamera->offset.vx - layer2ParallaxScrollX + g_FieldState.shakeX.currentOffset;
            g_BgLayer3StartEnvs[0].ofs[1] =
                g_CameraCenterY + g_FieldCamera->offset.vy - layer2ParallaxScrollY + g_FieldState.shakeY.currentOffset;
            SetDrawEnv(&renderData->bgDrenv3S, &g_BgLayer3StartEnvs[0]);
            g_BgLayer4StartEnvs[0].ofs[0] =
                g_CameraCenterX - g_FieldCamera->offset.vx - layer3ParallaxScrollX + g_FieldState.shakeX.currentOffset;
            g_BgLayer4StartEnvs[0].ofs[1] =
                g_CameraCenterY + g_FieldCamera->offset.vy - layer3ParallaxScrollY + g_FieldState.shakeY.currentOffset;
            SetDrawEnv(&renderData->bgDrenv4S, &g_BgLayer4StartEnvs[0]);
        } else {
            g_SceneDrawEnvs[1].ofs[0] =
                g_CameraCenterX - g_FieldCamera->offset.vx + g_CameraScrollX + g_FieldState.shakeX.currentOffset;
            g_SceneDrawEnvs[1].ofs[1] =
                g_CameraCenterY + g_FieldCamera->offset.vy + g_CameraScrollY + g_FieldState.shakeY.currentOffset + 232;
            SetDrawEnv(&g_FieldRenderData[1].sceneDrenv, &g_SceneDrawEnvs[1]);
            g_BgLayer3EndEnvs[1].ofs[0] =
                g_CameraCenterX - g_FieldCamera->offset.vx + g_CameraScrollX + g_FieldState.shakeX.currentOffset;
            g_BgLayer3EndEnvs[1].ofs[1] =
                g_CameraCenterY + g_FieldCamera->offset.vy + g_CameraScrollY + g_FieldState.shakeY.currentOffset + 232;
            SetDrawEnv(&g_FieldRenderData[1].bgDrenv3E, &g_BgLayer3EndEnvs[1]);
            g_BgLayer4EndEnvs[1].ofs[0] =
                g_CameraCenterX - g_FieldCamera->offset.vx + g_CameraScrollX + g_FieldState.shakeX.currentOffset;
            g_BgLayer4EndEnvs[1].ofs[1] =
                g_CameraCenterY + g_FieldCamera->offset.vy + g_CameraScrollY + g_FieldState.shakeY.currentOffset + 232;
            SetDrawEnv(&g_FieldRenderData[1].bgDrenv4E, &g_BgLayer4EndEnvs[1]);
            g_BgLayer3StartEnvs[1].ofs[0] =
                g_CameraCenterX - g_FieldCamera->offset.vx - layer2ParallaxScrollX + g_FieldState.shakeX.currentOffset;
            g_BgLayer3StartEnvs[1].ofs[1] = g_CameraCenterY + g_FieldCamera->offset.vy - layer2ParallaxScrollY +
                                            g_FieldState.shakeY.currentOffset + 232;
            SetDrawEnv(&g_FieldRenderData[1].bgDrenv3S, &g_BgLayer3StartEnvs[1]);
            g_BgLayer4StartEnvs[1].ofs[0] =
                g_CameraCenterX - g_FieldCamera->offset.vx - layer3ParallaxScrollX + g_FieldState.shakeX.currentOffset;
            g_BgLayer4StartEnvs[1].ofs[1] = g_CameraCenterY + g_FieldCamera->offset.vy - layer3ParallaxScrollY +
                                            g_FieldState.shakeY.currentOffset + 232;
            SetDrawEnv(&g_FieldRenderData[1].bgDrenv4S, &g_BgLayer4StartEnvs[1]);
        }
        g_FieldBgSourceOffsets.layer01.vx = 320 - g_CameraScrollX - g_CameraCenterX - g_FieldState.shakeX.currentOffset;
        g_FieldBgSourceOffsets.layer01.vy = 232 - g_CameraScrollY - g_CameraCenterY - g_FieldState.shakeY.currentOffset;
        g_FieldBgSourceOffsets.layer2.vx =
            layer2ParallaxScrollX + 320 - g_CameraCenterX - g_FieldState.shakeX.currentOffset;
        g_FieldBgSourceOffsets.layer2.vy =
            layer2ParallaxScrollY + 232 - g_CameraCenterY - g_FieldState.shakeY.currentOffset;
        g_FieldBgSourceOffsets.layer3.vx =
            layer3ParallaxScrollX + 320 - g_CameraCenterX - g_FieldState.shakeX.currentOffset;
        g_FieldBgSourceOffsets.layer3.vy =
            layer3ParallaxScrollY + 232 - g_CameraCenterY - g_FieldState.shakeY.currentOffset;
        return;
    }
    if (g_FieldState.movieCamDisabled == 1) {
        if (renderData == g_FieldRenderData) {
            g_SceneDrawEnvs[0].ofs[0] = g_CameraCenterX + g_CameraScrollX;
            g_SceneDrawEnvs[0].ofs[1] = g_CameraCenterY + g_CameraScrollY;
            SetDrawEnv(&renderData->sceneDrenv, &g_SceneDrawEnvs[0]);
        } else {
            g_SceneDrawEnvs[1].ofs[0] = g_CameraCenterX + g_CameraScrollX;
            g_SceneDrawEnvs[1].ofs[1] = g_CameraCenterY + g_CameraScrollY + 232;
            SetDrawEnv(&g_FieldRenderData[1].sceneDrenv, &g_SceneDrawEnvs[1]);
        }
    } else {
        if (renderData == g_FieldRenderData) {
            g_SceneDrawEnvs[0].ofs[0] = g_CameraCenterX - g_FieldCamera->offset.vx;
            g_SceneDrawEnvs[0].ofs[1] = g_CameraCenterY + g_FieldCamera->offset.vy;
            SetDrawEnv(&renderData->sceneDrenv, &g_SceneDrawEnvs[0]);
        } else {
            g_SceneDrawEnvs[1].ofs[0] = g_CameraCenterX - g_FieldCamera->offset.vx;
            g_SceneDrawEnvs[1].ofs[1] = g_CameraCenterY + g_FieldCamera->offset.vy + 232;
            SetDrawEnv(&g_FieldRenderData[1].sceneDrenv, &g_SceneDrawEnvs[1]);
        }
    }
}
#endif
