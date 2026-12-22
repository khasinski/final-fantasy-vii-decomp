//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <game.h>
#include <akao.h>
#include "snow.h"

extern s16 g_SnowLoopDepth;
extern u8 g_SnowLoopStart[4];
extern u8 g_SnowLoopCount[4];
extern s16 g_SnowScriptIndex;
extern u8 g_SnowTriggerEnabled[4];
extern u8 g_SnowTriggerTarget[4];
extern u8 g_SnowBranch;
extern u8 g_SnowScriptFlag;
extern u16 g_SnowButtons;
extern u16 g_SnowButtonMasks[];
extern u16 g_SnowSounds[];

// Handlers return zero to keep interpreting commands and one to yield.
typedef s32 (*SnowHandler)(const u8* cmd);

#ifndef SNOW_VARIABLE_POSE
extern SnowCommand g_SnowScripts[][64];
#endif

extern SnowHandler g_SnowScriptHandlers[14];
void SnowUpdatePose(void);
#ifdef SNOW_VARIABLE_POSE
void SnowBeginPose(s32 frames, s32 curve);
#else
void SnowBeginPose(s32 step, s32 frames, s32 curve);
#endif

// The first armed event with a pending signal interrupts the current wait.
// The landing test in SnowUpdateJump signals slot zero.
void SnowRunScript(void) {
    s32 i;
    const u8* cmd;

    // The trigger block precedes the scan in the original code.
    goto search;
trigger:
    g_SnowScriptIndex = g_SnowTriggerTarget[i];
    g_SnowTriggerPending[i] = 0;
    g_SnowTriggerEnabled[i] = 0;
    g_SnowPoseFramesLeft = 0;
    goto interpret;
search:
    for (i = 0; i < LEN(g_SnowTriggerEnabled); i++) {
        if (g_SnowTriggerEnabled[i] && g_SnowTriggerPending[i]) {
            goto trigger;
        }
    }
interpret:
    if (!g_SnowPoseFramesLeft) {
        while (1) {
#ifdef SNOW_VARIABLE_POSE
            cmd = g_SnowScriptData->commands[g_SnowRider.state.bytes[0] * 64 + g_SnowScriptIndex];
#else
            cmd = g_SnowScripts[g_SnowRider.state.bytes[0]][g_SnowScriptIndex];
#endif
            if (cmd[0] >= LEN(g_SnowScriptHandlers) || g_SnowScriptHandlers[cmd[0]](cmd)) {
                break;
            }
        }
    }
    SnowUpdatePose();
}

s32 SnowScriptStop(const u8* cmd) {
    return 1;
}

s32 SnowScriptSetPose(const u8* cmd) {
    g_SnowPoseId = cmd[1];
#ifdef SNOW_VARIABLE_POSE
    SnowBeginPose(cmd[2], cmd[3]);
#else
    SnowBeginPose(0, cmd[2], cmd[3]);
#endif
    g_SnowScriptIndex++;
    return 1;
}

s32 SnowScriptLoop(const u8* cmd) {
    if (g_SnowLoopDepth >= LEN(g_SnowLoopStart) - 1) {
        return 1;
    }
    g_SnowLoopDepth++;
    g_SnowLoopStart[g_SnowLoopDepth] = g_SnowScriptIndex + 1;
    g_SnowLoopCount[g_SnowLoopDepth] = cmd[1];
    g_SnowScriptIndex++;
    return 0;
}

s32 SnowScriptRepeat(const u8* cmd) {
    if (g_SnowLoopDepth <= 0) {
        return 1;
    }
    if (g_SnowLoopCount[g_SnowLoopDepth]) {
        g_SnowLoopCount[g_SnowLoopDepth]--;
        g_SnowScriptIndex = g_SnowLoopStart[g_SnowLoopDepth];
    } else {
        g_SnowLoopDepth--;
        g_SnowScriptIndex++;
    }
    return 0;
}

s32 SnowScriptGoto(const u8* cmd) {
    g_SnowScriptIndex = cmd[1];
    return 0;
}

s32 SnowScriptArmTrigger(const u8* cmd) {
    g_SnowTriggerEnabled[cmd[1]] = 1;
    g_SnowTriggerPending[cmd[1]] = 0;
    g_SnowTriggerTarget[cmd[1]] = cmd[2];
    g_SnowScriptIndex++;
    return 0;
}

s32 SnowScriptYield(const u8* cmd) {
    return 1;
}

s32 SnowScriptSetState(const u8* cmd) {
    g_SnowRider.state.value = cmd[1];
    return 1;
}

s32 SnowScriptJump(const u8* cmd) {
    s32 strength = cmd[1];

    g_SnowRider.gravity = 4096;
    g_SnowRider.airborneTicks = 1;
    // Only the original JP release keeps the same multiplier in both overlays.
#ifdef SNOW_VARIABLE_POSE
    g_SnowRider.velocity = -strength * 512;
#else
    g_SnowRider.velocity = -strength * 256;
#endif
    g_SnowScriptIndex++;
    return 0;
}

s32 SnowScriptWaitButton(const u8* cmd) {
    u16 buttons = g_SnowButtons;
    if (cmd[2]) {
        buttons = ~buttons;
    }
    if (buttons & g_SnowButtonMasks[cmd[1]]) {
        g_SnowScriptIndex++;
        return 0;
    }
    return 1;
}

s32 SnowScriptBranch(const u8* cmd) {
    if (g_SnowBranch) {
        g_SnowScriptIndex = cmd[g_SnowBranch];
    } else {
        g_SnowScriptIndex++;
    }
    return 0;
}

s32 SnowScriptDisarmTrigger(const u8* cmd) {
    g_SnowTriggerEnabled[cmd[1]] = 0;
    g_SnowScriptIndex++;
    return 0;
}

s32 SnowScriptSetFlag(const u8* cmd) {
    g_SnowScriptFlag = cmd[1];
    g_SnowScriptIndex++;
    return 0;
}

s32 SnowScriptSound(const u8* cmd) {
    // The script encodes the sound channel starting at 1.
    g_AkaoCmd.opcode = AKAO_PLAY_SLOT2 - 1 + cmd[1];
    g_AkaoCmd.params[0] = cmd[3];
    g_AkaoCmd.params[1] = g_SnowSounds[cmd[2]];
    AkaoExec();
    g_SnowScriptIndex++;
    return 0;
}
