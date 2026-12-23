#include "../../../src/retail/chocobo/chocobo_retail.h"
#include <libetc.h>

void ChocoboDrawBetPreview(s32 racerId) {
    MATRIX matrix;
    SVECTOR rotation;
    VECTOR position;
    Chocobo* racer = &g_ChocoboRacers[racerId];
    FieldModel* mount;
    FieldModelAnimation* animations;
    s32 animation;
    u32 pad;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0x800;
    RotMatrix(&rotation, &matrix);
    position.vx = g_ChocoboPreviewX;
    position.vy = g_ChocoboPreviewY;
    position.vz = g_ChocoboPreviewZ;
    TransMatrix(&matrix, &position);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    PushMatrix();

    animation = racer->effectMode == 2;
    mount = &g_ChocoboModelTable.data->models[racer->mountModel];
    animations = (FieldModelAnimation*)(mount->modelData + mount->animationOffset);
    // Holding R2 on the first pad hands manual preview controls to the second.
    if (g_ChocoboPadState.pressed & PAD_R2) {
        pad = g_ChocoboPadState.pressed >> 16;
        if (pad & PAD_LEFT) {
            g_ChocoboPreviewYaw++;
        }
        if (pad & PAD_RIGHT) {
            g_ChocoboPreviewYaw--;
        }
        if (pad & PAD_UP) {
            g_ChocoboPreviewPitch++;
        }
        if (pad & PAD_DOWN) {
            g_ChocoboPreviewPitch--;
        }
        if (pad & PAD_L1) {
            g_ChocoboPreviewRoll++;
        }
        if (pad & PAD_L2) {
            g_ChocoboPreviewRoll--;
        }
        if (pad & PAD_R1) {
            g_ChocoboPreviewZ -= 20;
            if (g_ChocoboPreviewZ < 150) {
                g_ChocoboPreviewZ = 150;
            }
        }
        if (pad & PAD_R2) {
            g_ChocoboPreviewZ += 20;
            if (g_ChocoboPreviewZ > 2048) {
                g_ChocoboPreviewZ = 2048;
            }
        }
        if (pad & PAD_SQUARE) {
            g_ChocoboPreviewX -= 20;
            if (g_ChocoboPreviewX < -1024) {
                g_ChocoboPreviewX = -1024;
            }
        }
        if (pad & PAD_CIRCLE) {
            g_ChocoboPreviewX += 20;
            if (g_ChocoboPreviewX > 1024) {
                g_ChocoboPreviewX = 1024;
            }
        }
        if (pad & PAD_TRIANGLE) {
            g_ChocoboPreviewY -= 20;
            if (g_ChocoboPreviewY < -1024) {
                g_ChocoboPreviewY = -1024;
            }
        }
        if (pad & PAD_CROSS) {
            g_ChocoboPreviewY += 20;
            if (g_ChocoboPreviewY > 1024) {
                g_ChocoboPreviewY = 1024;
            }
        }
        if (pad & PAD_SELECT) {
            g_ChocoboPreviewZ = 900;
            g_ChocoboPreviewY = 240;
            g_ChocoboPreviewX = 320;
        }
    } else if (g_ChocoboPadState.frame & 2) {
        g_ChocoboPreviewYaw++;
    }
    mount->rotationX = -g_ChocoboPreviewPitch;
    g_ChocoboModelTable.data->models[racer->riderModel].rotationX = -g_ChocoboPreviewPitch;
    mount->rotationY = -g_ChocoboPreviewYaw;
    g_ChocoboModelTable.data->models[racer->riderModel].rotationY = -g_ChocoboPreviewYaw;
    mount->rotationZ = -g_ChocoboPreviewRoll;
    g_ChocoboModelTable.data->models[racer->riderModel].rotationZ = -g_ChocoboPreviewRoll;
    g_ChocoboPreviewFrame += 256;
    if (g_ChocoboPreviewFrame >> 8 >= animations[animation].frameCount) {
        g_ChocoboPreviewFrame &= 0xFF;
    }
    *(u32*)getScratchAddr(0) = 3;
    KawaiBuildBoneMatrices(mount, &matrix, animation, g_ChocoboPreviewFrame >> 8);
    KawaiDrawModel(mount);
    *(u32*)getScratchAddr(0) = 3;
    KawaiBuildBoneMatrices(&g_ChocoboModelTable.data->models[racer->riderModel], &matrix, animation,
                           g_ChocoboPreviewFrame >> 8);
    KawaiDrawModel(&g_ChocoboModelTable.data->models[racer->riderModel]);
    PopMatrix();
}
