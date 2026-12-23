//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x04];
    /* 0x04 */ s16 unk04;
    /* 0x06 */ u8 pad06[0x06];
    /* 0x0C */ s16 state;
    /* 0x0E */ s16 pad0E;
    /* 0x10 */ s16 crouch;
    /* 0x12 */ s16 airFlag;
    /* 0x14 */ u8 pad14[0x20];
    /* 0x34 */ s32 velX;
    /* 0x38 */ s32 velY;
    /* 0x3C */ s32 velZ;
    /* 0x40 */ u8 pad40[0x32];
    /* 0x72 */ s16 animMode;
} SnowPlayer;

extern u32 g_SnowPadState;
extern u8 g_SnowPoseBaseA[];
extern u8 g_SnowPoseBaseB[];

void SnowBlendPose(void* a, void* b, void* c, void* d, s32 weight);
void SnowAlignYawToVel(SnowPlayer* player);

void SnowUpdatePlayerCrouch(SnowPlayer* player, s32 init) {
    s32 target;
    s32 crouch;

    if (init != 0) {
        player->unk04 = 0;
        player->crouch = 0;
        player->animMode = 4;
    }

    crouch = player->crouch;
    if (g_SnowPadState & 0x4080) {
        target = (player->unk04 == 0) ? 0x20 : 0;
    } else {
        target = 0;
    }

    if (crouch < target) {
        crouch += 2;
    } else if (crouch > target) {
        crouch -= 2;
        if (crouch < 0) {
            crouch = 0;
        }
    }
    player->crouch = crouch;

    SnowBlendPose(
        g_SnowPoseBaseA,
        g_SnowPoseBaseA + 0x26F8,
        g_SnowPoseBaseB,
        g_SnowPoseBaseB + 0x204,
        -rsin((crouch << 5) + 0x800));

    if (player->airFlag == 0) {
        player->velX -= player->velX >> 5;
        player->velZ -= player->velZ >> 5;
        SnowAlignYawToVel(player);
    }

    if (player->crouch == 0) {
        player->state = 1;
        player->animMode = 0;
    }
}
