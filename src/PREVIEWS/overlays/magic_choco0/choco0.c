//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"
#include <libc.h>

// Choco/Mog (チョコモグ), the chocobo-and-moogle summon.

typedef struct {
    s16 StartFrame;
    s16 AnimationFrame;
    SVECTOR Pos;
    union {
        SVECTOR Velocity; // dust, smoke
        struct {
            s16 pad0;
            s16 Angle;
        } stars;
        struct {
            s16* Script;
            MATRIX* SceneMatrix;
        } camera;
    } u;
    s16 Scale; // the camera effect keeps the caster index here
    char pad1[0xA];
} Choco0Data;

typedef struct {
    s16 Opcode;
    s16 FramesLeft;
    union {
        struct {
            s32 Distance; // to the other path
            s32 DistanceStep;
        } dolly;
        struct {
            s32 Progress; // 0 to 0x1000
            s32 ProgressStep;
        } ease;
    } u;
    s16 ActorIndex;
    s16 PartIndex;
    SVECTOR Pos;
    SVECTOR StartPos; // the acceleration for CAM_OP_ACCEL_TO
    SVECTOR Step;     // the whole displacement for CAM_OP_EASE_TO
} Choco0CameraPath;

extern Choco0Data g_BattleEffectSlots[];
extern SVECTOR g_BattleCameraTarget;

extern Choco0CameraPath choco0_camera_eye_path;
extern Choco0CameraPath choco0_camera_target_path;
extern Choco0CameraPath* choco0_camera_path_cur;
extern Choco0CameraPath* choco0_camera_path_other;
extern MATRIX choco0_scene_matrix;
extern MATRIX choco0_view_matrix;
extern s32 choco0_target_mask;
extern s16 choco0_camera_script_vars[2];

static void Choco0MainSetup(s32 targetMask, s32 callbackArg);

u_long choco0_texture[] = {
#include "magic_choco0/choco0_texture.inc"
};
u_long choco0_puff_anims[17][8] = {
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00000000, 0x7808002C, 0x3F403F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00000040, 0x7848002C, 0x3F403F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00000080, 0x7888002C, 0x3F403F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x000000C0, 0x78C8002C, 0x3F403F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00400000, 0x7908002C, 0x3F403F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00400040, 0x7948002C, 0x3F403F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00400080, 0x7988002C, 0x3F403F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x004000C0, 0x79C8002C, 0x3F403F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00800000, 0x7A08002C, 0x3F403F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00800040, 0x7A48002C, 0x3F403F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00800080, 0x7A88002C, 0x3F403F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x008000C0, 0x7AC8002C, 0x3F403F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00C00000, 0x7B08002C, 0x3E3F3F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00C00040, 0x7B48002C, 0x3E3F3F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00C00080, 0x7B88002C, 0x3E3F3F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFE0FFE0, 0x00C000C0, 0x7BC8002C, 0x3E3F3F40},
    {0x2023, 1, 0x00010000, 0x00000200, 0xFFF0FFF0, 0x00C00000, 0x7C08002D, 0x1F201F20},
};
SpriteAnim* choco0_puff_frames[16] = {
    (SpriteAnim*)choco0_puff_anims[0], (SpriteAnim*)choco0_puff_anims[1],
    (SpriteAnim*)choco0_puff_anims[2], (SpriteAnim*)choco0_puff_anims[3],
    (SpriteAnim*)choco0_puff_anims[4], (SpriteAnim*)choco0_puff_anims[5],
    (SpriteAnim*)choco0_puff_anims[6], (SpriteAnim*)choco0_puff_anims[7],
    (SpriteAnim*)choco0_puff_anims[8], (SpriteAnim*)choco0_puff_anims[9],
    (SpriteAnim*)choco0_puff_anims[10], (SpriteAnim*)choco0_puff_anims[11],
    (SpriteAnim*)choco0_puff_anims[12], (SpriteAnim*)choco0_puff_anims[13],
    (SpriteAnim*)choco0_puff_anims[14], (SpriteAnim*)choco0_puff_anims[15],
};
// 8-frame swirl eye animation (reached via &choco0_puff_frames[16] below).
u_long choco0_swirl_eye_anim[50] = {
    0x2023, 8,
    0x00010000, 0x00000000, 0xFFE0FFE0, 0x00800000, 0x7D48002F, 0x40404040,
    0x00010000, 0x00000000, 0xFFE0FFE0, 0x00800040, 0x7D48002F, 0x40404040,
    0x00010000, 0x00000000, 0xFFE0FFE0, 0x00800080, 0x7D48002F, 0x40404040,
    0x00010000, 0x00000200, 0xFFE0FFE0, 0x008000C0, 0x7D48002F, 0x40403F40,
    0x00010000, 0x00000200, 0xFFE0FFE0, 0x00C00000, 0x7D48002F, 0x3F404040,
    0x00010000, 0x00000200, 0xFFE0FFE0, 0x00C00040, 0x7D48002F, 0x3F404040,
    0x00010000, 0x00000200, 0xFFE0FFE0, 0x00C00080, 0x7D48002F, 0x3F404040,
    0x00010000, 0x00000200, 0xFFE0FFE0, 0x00C000C0, 0x7D48002F, 0x3F403F40,
};
u_long choco0_model[] = {
#include "magic_choco0/choco0_model.inc"
};
SVECTOR choco0_scene_rot = {0, 0, 0, 0};
SVECTOR choco0_model_pos = {0, 0, -15000, 0};
s16 choco0_camera_script_a[80] = {
    CAM_SET_POS(CAM_TARGET, 0, 0, -15000),
    CAM_SET_POS(CAM_EYE, 0, -500, 5000),
    CAM_HOLD(CAM_TARGET, 24),
    CAM_HOLD(CAM_EYE, 24),
    CAM_ATTACH(CAM_TARGET, 3, 0),
    CAM_ATTACH(CAM_EYE, 3, 0),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -500, -1000, 1000),
    CAM_MOVE_TO(CAM_EYE, 20, -800, -1200, 3000),
    CAM_MOVE_TO(CAM_EYE, 20, -2000, -1500, 5000),
    CAM_HOLD(CAM_TARGET, 20),
    CAM_HOLD(CAM_EYE, 20),
    CAM_DETACH(CAM_TARGET),
    CAM_DETACH(CAM_EYE),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -5000, -5000, -5000),
    CAM_HOLD(CAM_TARGET, 40),
    CAM_HOLD(CAM_EYE, 40),
    CAM_SET_POS(CAM_TARGET, 0, -200, -5000),
    CAM_SET_POS(CAM_EYE, 0, -300, -7000),
    CAM_HOLD(CAM_TARGET, 50),
    CAM_HOLD(CAM_EYE, 50),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -10000, -5000, -5000),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_HOLD(CAM_EYE, 15),
    CAM_END,
    0,
};
s16 choco0_camera_script_b[74] = {
    CAM_SET_POS(CAM_TARGET, 0, 0, -15000),
    CAM_SET_POS(CAM_EYE, 0, -1000, 5000),
    CAM_HOLD(CAM_TARGET, 24),
    CAM_HOLD(CAM_EYE, 24),
    CAM_ATTACH(CAM_TARGET, 3, 0),
    CAM_ATTACH(CAM_EYE, 3, 0),
    CAM_SET_POS(CAM_TARGET, 0, 0, 1000),
    CAM_SET_POS(CAM_EYE, -800, -500, 1000),
    CAM_MOVE_TO(CAM_EYE, 20, -6000, -500, 2000),
    CAM_HOLD(CAM_TARGET, 20),
    CAM_HOLD(CAM_EYE, 20),
    CAM_DETACH(CAM_TARGET),
    CAM_DETACH(CAM_EYE),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -2000, -2000, -7000),
    CAM_HOLD(CAM_TARGET, 40),
    CAM_HOLD(CAM_EYE, 40),
    CAM_SET_POS(CAM_TARGET, 0, -200, -5000),
    CAM_SET_POS(CAM_EYE, 0, -300, -7000),
    CAM_HOLD(CAM_TARGET, 50),
    CAM_HOLD(CAM_EYE, 50),
    CAM_SET_POS(CAM_TARGET, 0, 0, 0),
    CAM_SET_POS(CAM_EYE, -10000, -5000, -5000),
    CAM_HOLD(CAM_TARGET, 15),
    CAM_HOLD(CAM_EYE, 15),
    CAM_END,
};
MATRIX choco0_sprite_matrix = {
    {
        {0},
    },
    {0},
};
SpriteRenderDesc choco0_dust_desc = {0, {128, 128, 128, 46}, 0, 0};
BattleSpriteDesc choco0_screen_quad = {-128, -96, 0, 0, 255, 191, 128, 128, 128, 44, 141, 16368};
MATRIX choco0_screen_matrix = {
    {
        {4096},
        {0, 4096},
        {0, 0, 4096},
    },
    {0},
};
VECTOR* choco0_scratch_vec = (void*)0x1F800000;
SpriteRenderDesc choco0_star_desc = {&choco0_texture[33080], {128, 128, 128, 44}, 0, 0};
SVECTOR* choco0_scratch_svec = (void*)0x1F800000;
SpriteRenderDesc choco0_smoke_desc = {0, {128, 128, 128, 46}, 0, 0};
SVECTOR choco0_left_eye_offset = {-50, 80, -90, 0};
SVECTOR choco0_right_eye_offset = {50, 80, -90, 0};
MATRIX choco0_left_eye_matrix = {
    {
        {512},
        {0, 512},
        {0, 0, 512},
    },
    {0},
};
MATRIX choco0_right_eye_matrix = {
    {
        {512},
        {0, 512},
        {0, 0, 512},
    },
    {0},
};
// &choco0_puff_frames[16] is choco0_swirl_eye_anim; keeping this expression preserves the relocation symbol.
SpriteRenderDesc choco0_swirl_eye_desc = {&choco0_puff_frames[16], {128, 128, 128, 44}, 0, 0};
RECT choco0_clear_rect = {960, 0, 32, 64};

EffectModel* MAGIC_Choco0(s32 targetMask, s32 callbackArg) {
    Choco0MainSetup(targetMask, callbackArg);
    return (EffectModel*)choco0_model;
}

static s32 Choco0ReadScriptValue(s16** script) {
    s32 word;
    s16* cursor;

    cursor = *script;
    *script = cursor + 1;
    word = *cursor;
    if (word < 0) {
        word = choco0_camera_script_vars[-word - 1];
    }
    return word;
}

static void Choco0UpdateCamera(void) {
    Choco0Data* effect;
    SVECTOR* delta;
    SVECTOR* otherEnd;
    VECTOR* worldPos;
    s32 i;
    u16 command;
    s32 t;
    u8 unused[0x100];
    s32 flag;

    otherEnd = (SVECTOR*)getScratchAddr(2);
    worldPos = (VECTOR*)getScratchAddr(4);
    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    delta = (SVECTOR*)getScratchAddr(0);
    if (g_BattlePaused == 0) {
        if (effect->AnimationFrame == 0) {
            choco0_camera_eye_path.ActorIndex = -1;
            choco0_camera_target_path.ActorIndex = -1;
            choco0_camera_eye_path.FramesLeft = 0;
            choco0_camera_target_path.FramesLeft = 0;
            effect->AnimationFrame = 1;
        }
        while (choco0_camera_eye_path.FramesLeft == 0 || choco0_camera_target_path.FramesLeft == 0) {
            command = *effect->u.camera.Script++;
            if (command & CAM_EYE) {
                choco0_camera_path_cur = &choco0_camera_eye_path;
                choco0_camera_path_other = &choco0_camera_target_path;
            } else {
                choco0_camera_path_cur = &choco0_camera_target_path;
                choco0_camera_path_other = &choco0_camera_eye_path;
            }
            choco0_camera_path_cur->Opcode = command & ~(CAM_EYE | CAM_TARGET);
            switch (choco0_camera_path_cur->Opcode) {
            case CAM_OP_HOLD:
                choco0_camera_path_cur->FramesLeft = Choco0ReadScriptValue(&effect->u.camera.Script);
                break;
            case CAM_OP_SET_POS:
                choco0_camera_path_cur->Pos.vx = *effect->u.camera.Script++;
                choco0_camera_path_cur->Pos.vy = *effect->u.camera.Script++;
                choco0_camera_path_cur->Pos.vz = *effect->u.camera.Script++;
                break;
            case CAM_OP_MOVE_TO:
                choco0_camera_path_cur->FramesLeft = Choco0ReadScriptValue(&effect->u.camera.Script);
                choco0_camera_path_cur->Step.vx =
                    (*effect->u.camera.Script++ - choco0_camera_path_cur->Pos.vx) / choco0_camera_path_cur->FramesLeft;
                choco0_camera_path_cur->Step.vy =
                    (*effect->u.camera.Script++ - choco0_camera_path_cur->Pos.vy) / choco0_camera_path_cur->FramesLeft;
                choco0_camera_path_cur->Step.vz =
                    (*effect->u.camera.Script++ - choco0_camera_path_cur->Pos.vz) / choco0_camera_path_cur->FramesLeft;
                break;
            case CAM_OP_DOLLY_TO:
                delta->vx = choco0_camera_path_other->Pos.vx - choco0_camera_path_cur->Pos.vx;
                delta->vy = choco0_camera_path_other->Pos.vy - choco0_camera_path_cur->Pos.vy;
                delta->vz = choco0_camera_path_other->Pos.vz - choco0_camera_path_cur->Pos.vz;
                choco0_camera_path_cur->u.dolly.Distance =
                    SquareRoot0(delta->vx * delta->vx + delta->vy * delta->vy + delta->vz * delta->vz);
                choco0_camera_path_cur->StartPos = choco0_camera_path_cur->Pos;
                choco0_camera_path_cur->FramesLeft = Choco0ReadScriptValue(&effect->u.camera.Script);
                delta->vx = *effect->u.camera.Script++;
                delta->vy = *effect->u.camera.Script++;
                delta->vz = *effect->u.camera.Script++;
                choco0_camera_path_cur->Step.vx =
                    (delta->vx - choco0_camera_path_cur->Pos.vx) / choco0_camera_path_cur->FramesLeft;
                choco0_camera_path_cur->Step.vy =
                    (delta->vy - choco0_camera_path_cur->Pos.vy) / choco0_camera_path_cur->FramesLeft;
                choco0_camera_path_cur->Step.vz =
                    (delta->vz - choco0_camera_path_cur->Pos.vz) / choco0_camera_path_cur->FramesLeft;
                if (choco0_camera_path_other->Opcode == CAM_OP_MOVE_TO) {
                    otherEnd->vx = choco0_camera_path_other->Pos.vx +
                                   choco0_camera_path_other->Step.vx * choco0_camera_path_other->FramesLeft;
                    otherEnd->vy = choco0_camera_path_other->Pos.vy +
                                   choco0_camera_path_other->Step.vy * choco0_camera_path_other->FramesLeft;
                    otherEnd->vz = choco0_camera_path_other->Pos.vz +
                                   choco0_camera_path_other->Step.vz * choco0_camera_path_other->FramesLeft;
                } else {
                    otherEnd->vx = choco0_camera_path_other->Pos.vx;
                    otherEnd->vy = choco0_camera_path_other->Pos.vy;
                    otherEnd->vz = choco0_camera_path_other->Pos.vz;
                }
                delta->vx -= otherEnd->vx;
                delta->vy -= otherEnd->vy;
                delta->vz -= otherEnd->vz;
                choco0_camera_path_cur->u.dolly.DistanceStep =
                    (SquareRoot0(delta->vx * delta->vx + delta->vy * delta->vy + delta->vz * delta->vz) -
                     choco0_camera_path_cur->u.dolly.Distance) /
                    choco0_camera_path_cur->FramesLeft;
                break;
            case CAM_OP_ACCEL_TO:
                choco0_camera_path_cur->FramesLeft = Choco0ReadScriptValue(&effect->u.camera.Script);
                delta->vx = *effect->u.camera.Script++ - choco0_camera_path_cur->Pos.vx;
                delta->vy = *effect->u.camera.Script++ - choco0_camera_path_cur->Pos.vy;
                delta->vz = *effect->u.camera.Script++ - choco0_camera_path_cur->Pos.vz;
                choco0_camera_path_cur->StartPos.vx =
                    ((delta->vx - choco0_camera_path_cur->Step.vx * choco0_camera_path_cur->FramesLeft) * 2) /
                    (choco0_camera_path_cur->FramesLeft * choco0_camera_path_cur->FramesLeft);
                choco0_camera_path_cur->StartPos.vy =
                    ((delta->vy - choco0_camera_path_cur->Step.vy * choco0_camera_path_cur->FramesLeft) * 2) /
                    (choco0_camera_path_cur->FramesLeft * choco0_camera_path_cur->FramesLeft);
                choco0_camera_path_cur->StartPos.vz =
                    ((delta->vz - choco0_camera_path_cur->Step.vz * choco0_camera_path_cur->FramesLeft) * 2) /
                    (choco0_camera_path_cur->FramesLeft * choco0_camera_path_cur->FramesLeft);
                break;
            case CAM_OP_EASE_TO:
                choco0_camera_path_cur->FramesLeft = Choco0ReadScriptValue(&effect->u.camera.Script);
                choco0_camera_path_cur->u.ease.Progress = 0;
                choco0_camera_path_cur->StartPos.vx = choco0_camera_path_cur->Pos.vx;
                choco0_camera_path_cur->StartPos.vy = choco0_camera_path_cur->Pos.vy;
                choco0_camera_path_cur->StartPos.vz = choco0_camera_path_cur->Pos.vz;
                choco0_camera_path_cur->u.ease.ProgressStep = 0x1000 / choco0_camera_path_cur->FramesLeft;
                choco0_camera_path_cur->Step.vx = *effect->u.camera.Script++ - choco0_camera_path_cur->Pos.vx;
                choco0_camera_path_cur->Step.vy = *effect->u.camera.Script++ - choco0_camera_path_cur->Pos.vy;
                choco0_camera_path_cur->Step.vz = *effect->u.camera.Script++ - choco0_camera_path_cur->Pos.vz;
                break;
            case CAM_OP_ATTACH:
                choco0_camera_path_cur->ActorIndex = *effect->u.camera.Script++;
                if (choco0_camera_path_cur->ActorIndex == 0) {
                    choco0_camera_path_cur->ActorIndex = effect->Scale;
                }
                choco0_camera_path_cur->PartIndex = *effect->u.camera.Script++;
                break;
            case CAM_OP_DETACH:
                choco0_camera_path_cur->ActorIndex = -1;
                break;
            default:
                effect->StartFrame = EFFECT_DONE;
                return;
            }
        }
        choco0_camera_path_cur = &choco0_camera_eye_path;
        choco0_camera_path_other = &choco0_camera_target_path;
        for (i = 0; i < 2; i++) {
            switch (choco0_camera_path_cur->Opcode) {
            case CAM_OP_HOLD:
            case CAM_OP_SET_POS:
                break;
            case CAM_OP_ACCEL_TO:
                choco0_camera_path_cur->Step.vx += choco0_camera_path_cur->StartPos.vx;
                choco0_camera_path_cur->Step.vy += choco0_camera_path_cur->StartPos.vy;
                choco0_camera_path_cur->Step.vz += choco0_camera_path_cur->StartPos.vz;
            case CAM_OP_MOVE_TO:
                choco0_camera_path_cur->Pos.vx += choco0_camera_path_cur->Step.vx;
                choco0_camera_path_cur->Pos.vy += choco0_camera_path_cur->Step.vy;
                choco0_camera_path_cur->Pos.vz += choco0_camera_path_cur->Step.vz;
                break;
            case CAM_OP_DOLLY_TO:
                choco0_camera_path_cur->StartPos.vx += choco0_camera_path_cur->Step.vx;
                choco0_camera_path_cur->StartPos.vy += choco0_camera_path_cur->Step.vy;
                choco0_camera_path_cur->StartPos.vz += choco0_camera_path_cur->Step.vz;
                choco0_camera_path_cur->u.dolly.Distance += choco0_camera_path_cur->u.dolly.DistanceStep;
                worldPos->vx = choco0_camera_path_other->Pos.vx - choco0_camera_path_cur->StartPos.vx;
                worldPos->vy = choco0_camera_path_other->Pos.vy - choco0_camera_path_cur->StartPos.vy;
                worldPos->vz = choco0_camera_path_other->Pos.vz - choco0_camera_path_cur->StartPos.vz;
                VectorNormalS(worldPos, delta);
                choco0_camera_path_cur->Pos.vx =
                    choco0_camera_path_other->Pos.vx - ((delta->vx * choco0_camera_path_cur->u.dolly.Distance) >> 12);
                choco0_camera_path_cur->Pos.vy =
                    choco0_camera_path_other->Pos.vy - ((delta->vy * choco0_camera_path_cur->u.dolly.Distance) >> 12);
                choco0_camera_path_cur->Pos.vz =
                    choco0_camera_path_other->Pos.vz - ((delta->vz * choco0_camera_path_cur->u.dolly.Distance) >> 12);
                break;
            case CAM_OP_EASE_TO:
                t = choco0_camera_path_cur->u.ease.Progress += choco0_camera_path_cur->u.ease.ProgressStep;
                t = rsin(rsin(t / 4) / 4);
                choco0_camera_path_cur->Pos.vx =
                    choco0_camera_path_cur->StartPos.vx + ((choco0_camera_path_cur->Step.vx * t) >> 12);
                choco0_camera_path_cur->Pos.vy =
                    choco0_camera_path_cur->StartPos.vy + ((choco0_camera_path_cur->Step.vy * t) >> 12);
                choco0_camera_path_cur->Pos.vz =
                    choco0_camera_path_cur->StartPos.vz + ((choco0_camera_path_cur->Step.vz * t) >> 12);
                break;
            }
            choco0_camera_path_cur->FramesLeft--;
            choco0_camera_path_cur = &choco0_camera_target_path;
            choco0_camera_path_other = &choco0_camera_eye_path;
        }
    }
    if (effect->u.camera.SceneMatrix) {
        SetRotMatrix(effect->u.camera.SceneMatrix);
        SetTransMatrix(effect->u.camera.SceneMatrix);
        if (choco0_camera_eye_path.ActorIndex == -1) {
            RotTrans(&choco0_camera_eye_path.Pos, worldPos, &flag);
            g_BattleCameraPos.vx = worldPos->vx;
            g_BattleCameraPos.vy = worldPos->vy;
            g_BattleCameraPos.vz = worldPos->vz;
        } else {
            ApplyRotMatrix(&choco0_camera_eye_path.Pos, worldPos);
            if (choco0_camera_eye_path.PartIndex != -1) {
                BattleGetPartPosition(choco0_camera_eye_path.ActorIndex, choco0_camera_eye_path.PartIndex, delta);
            } else {
                delta->vx = g_BattleModels[choco0_camera_eye_path.ActorIndex].rootTrans.vx;
                delta->vy = g_BattleModels[choco0_camera_eye_path.ActorIndex].rootTrans.vy;
                delta->vz = g_BattleModels[choco0_camera_eye_path.ActorIndex].rootTrans.vz;
            }
            g_BattleCameraPos.vx = worldPos->vx + delta->vx;
            g_BattleCameraPos.vy = worldPos->vy + delta->vy;
            g_BattleCameraPos.vz = worldPos->vz + delta->vz;
            SetRotMatrix(effect->u.camera.SceneMatrix);
            SetTransMatrix(effect->u.camera.SceneMatrix);
        }
        if (choco0_camera_target_path.ActorIndex == -1) {
            RotTrans(&choco0_camera_target_path.Pos, worldPos, &flag);
            g_BattleCameraTarget.vx = worldPos->vx;
            g_BattleCameraTarget.vy = worldPos->vy;
            g_BattleCameraTarget.vz = worldPos->vz;
        } else {
            ApplyRotMatrix(&choco0_camera_target_path.Pos, worldPos);
            if (choco0_camera_target_path.PartIndex != -1) {
                BattleGetPartPosition(choco0_camera_target_path.ActorIndex, choco0_camera_target_path.PartIndex, delta);
            } else {
                delta->vx = g_BattleModels[choco0_camera_target_path.ActorIndex].rootTrans.vx;
                delta->vy = g_BattleModels[choco0_camera_target_path.ActorIndex].rootTrans.vy;
                delta->vz = g_BattleModels[choco0_camera_target_path.ActorIndex].rootTrans.vz;
            }
            g_BattleCameraTarget.vx = worldPos->vx + delta->vx;
            g_BattleCameraTarget.vy = worldPos->vy + delta->vy;
            g_BattleCameraTarget.vz = worldPos->vz + delta->vz;
        }
    } else {
        g_BattleCameraPos = choco0_camera_eye_path.Pos;
        g_BattleCameraTarget = choco0_camera_target_path.Pos;
    }
}

static void Choco0SpawnCamera(s16* script, MATRIX* sceneMatrix, s32 callbackArg) {
    Choco0Data* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(Choco0UpdateCamera)];
    effect->u.camera.Script = script;
    effect->u.camera.SceneMatrix = sceneMatrix;
    effect->Scale = callbackArg;
}

static MATRIX* Choco0SetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias) {
    VECTOR dir;
    s32 flag;

    choco0_sprite_matrix.m[0][0] = choco0_sprite_matrix.m[1][1] = choco0_sprite_matrix.m[2][2] = scale;
    SetRotMatrix(&choco0_view_matrix);
    SetTransMatrix(&choco0_view_matrix);
    RotTrans(pos, (VECTOR*)choco0_sprite_matrix.t, &flag);
    if (depthBias) {
        VectorNormal((VECTOR*)choco0_sprite_matrix.t, &dir);
        choco0_sprite_matrix.t[0] += (depthBias * dir.vx) >> 12;
        choco0_sprite_matrix.t[1] += (depthBias * dir.vy) >> 12;
        choco0_sprite_matrix.t[2] += (depthBias * dir.vz) >> 12;
    }
    SetRotMatrix(&choco0_sprite_matrix);
    SetTransMatrix(&choco0_sprite_matrix);
    return &choco0_sprite_matrix;
}

static void Choco0RenderDust(void) {
    Choco0Data* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    Choco0SetSpriteMatrix(&effect->Pos, effect->Scale, 0);
    choco0_dust_desc.frames = choco0_puff_frames[effect->AnimationFrame];
    g_BattlePrim = BattleSpriteAnimAdd(&choco0_dust_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->AnimationFrame >= 16) {
            effect->StartFrame = EFFECT_DONE;
        } else {
            effect->Pos.vx += effect->u.Velocity.vx;
            effect->Pos.vy += effect->u.Velocity.vy;
            effect->Pos.vz += effect->u.Velocity.vz;
            effect->u.Velocity.vx = (effect->u.Velocity.vx * 7) >> 3;
            effect->u.Velocity.vz = (effect->u.Velocity.vz * 7) >> 3;
        }
    }
}

static void Choco0SpawnDust(void) {
    Choco0Data* effect;
    Choco0Data* child;
    s32 i;
    s32 speed;
    s32 angle;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 3; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(Choco0RenderDust)];
        child->Pos.vx = choco0_model_pos.vx;
        child->Pos.vy = choco0_model_pos.vy;
        child->Pos.vz = choco0_model_pos.vz;
        speed = rand() % 100 + 100;
        angle = rand() & 0x7FF;
        child->u.Velocity.vx = (rcos(angle) * speed) >> 12;
        child->u.Velocity.vy = -(rand() % 30 + 20);
        child->u.Velocity.vz = (-rsin(angle) * speed) >> 12;
        child->Scale = rand() % 0x800 + 0x1000;
    }
    if (++effect->AnimationFrame >= 60) {
        effect->StartFrame = EFFECT_DONE;
    }
}

static void Choco0RenderBoom(void) {
    Choco0Data* effect;
    s32 phase;
    s16 scale;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    phase = effect->AnimationFrame % 7;
    if (phase < 3) {
        scale = (phase << 12) / 3 + 0x1000;
        choco0_screen_matrix.m[1][1] = scale;
        choco0_screen_matrix.m[0][0] = scale;
    } else {
        phase -= 3;
        scale = -(phase << 12) / 4 + 0x2000;
        choco0_screen_matrix.m[1][1] = scale;
        choco0_screen_matrix.m[0][0] = scale;
    }
    choco0_screen_matrix.t[2] = ReadGeomScreen() * 8;
    SetRotMatrix(&choco0_screen_matrix);
    SetTransMatrix(&choco0_screen_matrix);
    g_BattlePrim = BattleEffectSpriteAdd(&choco0_screen_quad, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->AnimationFrame >= 20) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void Choco0MoveModel(void) {
    Choco0Data* effect;
    s32 frame;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused) {
        return;
    }
    frame = effect->AnimationFrame;
    if (frame < 60) {
        choco0_model_pos.vz = frame * 250 - 15000;
    } else if ((frame -= 60) < 20) {
        if (frame == 19) {
            choco0_model_pos.vz = -5000;
            choco0_model_pos.vx = -750;
            g_BattleModels[EFFECT_MODEL_SLOT].rootRot.vy += 0x400;
        }
    } else if ((frame -= 20) >= 50) {
        effect->StartFrame = EFFECT_DONE;
        return;
    }
    SetRotMatrix(&choco0_scene_matrix);
    SetTransMatrix(&choco0_scene_matrix);
    RotTrans(&choco0_model_pos, choco0_scratch_vec, (s32*)(choco0_scratch_vec + 1));
    g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vx = choco0_scratch_vec->vx;
    g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vy = choco0_scratch_vec->vy;
    g_BattleModels[EFFECT_MODEL_SLOT].rootTrans.vz = choco0_scratch_vec->vz;
    effect->AnimationFrame++;
}

static void Choco0RenderStars(void) {
    Choco0Data* effect;
    s32 i;
    s32 angle;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    angle = effect->u.stars.Angle;
    for (i = 0; i < 4; i++) {
        choco0_scratch_svec->vx = effect->Pos.vx + ((rsin(angle) * 150) >> 12);
        choco0_scratch_svec->vy = effect->Pos.vy;
        choco0_scratch_svec->vz = effect->Pos.vz + ((rcos(angle) * 150) >> 12);
        angle += 0x400;
        Choco0SetSpriteMatrix(choco0_scratch_svec, 0x500, 0);
        g_BattlePrim = BattleSpriteAnimAdd(&choco0_star_desc, g_cDb->ot, 12, g_BattlePrim);
    }
    if (g_BattlePaused == 0) {
        if (++effect->AnimationFrame >= 35) {
            effect->StartFrame = EFFECT_DONE;
        } else {
            effect->u.stars.Angle += 0x40;
        }
    }
}

static void Choco0RenderSmoke(void) {
    Choco0Data* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    Choco0SetSpriteMatrix(&effect->Pos, effect->Scale, 0);
    choco0_smoke_desc.frames = choco0_puff_frames[effect->AnimationFrame];
    g_BattlePrim = BattleSpriteAnimAdd(&choco0_smoke_desc, g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->AnimationFrame >= 16) {
            effect->StartFrame = EFFECT_DONE;
        } else {
            effect->Pos.vy += effect->u.Velocity.vy;
        }
    }
}

static void Choco0SpawnSmoke(void) {
    Choco0Data* effect;
    Choco0Data* child;
    s32 i;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    if (g_BattlePaused) {
        return;
    }
    for (i = 0; i < 3; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(Choco0RenderSmoke)];
        child->Pos.vx = rand() % 4000 - 2000;
        child->Pos.vy = 0;
        child->Pos.vz = rand() % 3000 - 3000;
        child->u.Velocity.vx = 0;
        child->u.Velocity.vy = -(rand() % 30 + 20);
        child->u.Velocity.vz = 0;
        child->Scale = rand() % 0x2000 + 0x1000;
    }
    if (++effect->AnimationFrame >= 50) {
        effect->StartFrame = EFFECT_DONE;
    }
}

static void Choco0RenderSwirlEyes(void) {
    Choco0Data* effect;
    s32 flag;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SetRotMatrix(&g_BattleModels[EFFECT_MODEL_SLOT].boneTransforms[13].m);
    SetTransMatrix(&g_BattleModels[EFFECT_MODEL_SLOT].boneTransforms[13].m);
    RotTrans(&choco0_left_eye_offset, (VECTOR*)choco0_left_eye_matrix.t, &flag);
    RotTrans(&choco0_right_eye_offset, (VECTOR*)choco0_right_eye_matrix.t, &flag);
    choco0_swirl_eye_desc.frameIndex = effect->AnimationFrame & 7;
    SetRotMatrix(&choco0_left_eye_matrix);
    SetTransMatrix(&choco0_left_eye_matrix);
    g_BattlePrim = BattleSpriteAnimAdd(&choco0_swirl_eye_desc, &g_cDb->otFront[1], 0, g_BattlePrim);
    SetRotMatrix(&choco0_right_eye_matrix);
    SetTransMatrix(&choco0_right_eye_matrix);
    g_BattlePrim = BattleSpriteAnimAdd(&choco0_swirl_eye_desc, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (g_BattlePaused == 0) {
        if (++effect->AnimationFrame >= 50) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void Choco0AnimationUpdate(void) {
    Choco0Data* effect;
    Choco0Data* child;
    BattleEvent* event;
    s32 frame;
    s32 i;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    CompMatrix(&g_BattleWorldView.m, &choco0_scene_matrix, &choco0_view_matrix);
    if (g_BattlePaused) {
        return;
    }
    frame = effect->AnimationFrame;
    if (frame < 5) {
        if (frame == 4) {
            event = BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_START);
            event->pos.vx = 0;
            event->pos.vy = 0;
            event->pos.vz = choco0_scene_matrix.t[2] - 15000;
            event->u.rotY = choco0_scene_rot.vy + 0x800;
        }
    } else if ((frame -= 5) < 20) {
        if (frame == 0) {
            BattleEffectRegister(Choco0SpawnDust);
            BattleEffectRegister(Choco0MoveModel);
            BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, SFX_CHOCO0_RUN_1, SFX_CHOCO0_RUN_2,
                              SFX_CHOCO0_RUN_3);
        }
    } else if ((frame -= 20) >= 20 && (frame -= 20) >= 20) {
        if ((frame -= 20) < 20) {
            if (frame == 0) {
                BattleEffectRegister(Choco0RenderBoom);
                BattleEffectRegister(Choco0SpawnSmoke);
            }
            if (frame == 19) {
                BattleEnqueueClearImage(&choco0_clear_rect, 0, 0, 0);
            }
            if (frame == 0) {
                BattleAkaoCommand(AKAO_PLAY_THREE_SOUNDS, AKAO_PAN_CENTER, SFX_CHOCO0_BOOM_1, SFX_CHOCO0_BOOM_2,
                                  SFX_CHOCO0_BOOM_3);
            }
        } else if ((frame -= 20) < 25) {
            if (frame == 0) {
                child = &g_BattleEffectSlots[BattleEffectRegister(Choco0RenderStars)];
                child->Pos.vx = 50;
                child->Pos.vy = -500;
                child->Pos.vz = -5000;
                BattleEffectRegister(Choco0RenderSwirlEyes);
            }
        } else if ((frame -= 25) >= 5) {
            if ((frame -= 5) < 20) {
                if (frame == 18) {
                    BattleEventQueuePush(BATTLE_EVENT_EFFECT_MODEL_END);
                }
            } else if ((frame -= 20) < 15) {
                if (frame == 0) {
                    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
                        if ((choco0_target_mask >> i) & 1) {
                            BattleQueueTargetImpact(i);
                        }
                    }
                }
            } else {
                effect->StartFrame = EFFECT_DONE;
            }
        }
    }
    effect->AnimationFrame++;
}

static void Choco0MainSetup(s32 targetMask, s32 callbackArg) {
    SVECTOR center;

    BattleSetLoadTimToVram(choco0_texture, 0, 0, 0);
    choco0_target_mask = targetMask;
    BattleEntityGetCenter(targetMask, &center);
    choco0_scene_matrix.t[0] = choco0_scene_matrix.t[1] = 0;
    choco0_scene_matrix.t[2] = center.vz;
    if (center.vz < g_BattleModels[callbackArg].rootTrans.vz) {
        choco0_scene_rot.vy = 0x800;
    }
    RotMatrixYXZ(&choco0_scene_rot, &choco0_scene_matrix);
    BattleEffectRegister(Choco0AnimationUpdate);
    if (rand() & 0x100) {
        Choco0SpawnCamera(choco0_camera_script_a, &choco0_scene_matrix, callbackArg);
    } else {
        Choco0SpawnCamera(choco0_camera_script_b, &choco0_scene_matrix, callbackArg);
    }
}
