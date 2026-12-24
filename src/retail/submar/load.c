//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Loads the two pieces of music, sets the volumes and starts the two sounds that go on all the time.
void SubLoadMusic(u8 mission) {
    SystemLoadFileBySector(g_SubMusicFiles[0].lba, g_SubMusicFiles[0].size, g_SubStoryMusic, 0);
    while (SystemCdromReadChain() != 0) {
    }

    SystemLoadFileBySector(g_SubMusicFiles[1].lba, g_SubMusicFiles[1].size, g_SubAlertMusic, 0);
    while (SystemCdromReadChain() != 0) {
    }

    g_AkaoCmd.opcode = AKAO_VOLUME_SET;
    g_AkaoCmd.params[0] = 1;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT2;
    g_AkaoCmd.params[0] = 0x7E;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT1;
    g_AkaoCmd.params[0] = 1;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT0;
    g_AkaoCmd.params[0] = 1;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT3;
    g_AkaoCmd.params[0] = 0x7E;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_PLAY_SLOT1;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    g_AkaoCmd.params[1] = SUB_SOUND_ENGINES;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_PLAY_SLOT0;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    g_AkaoCmd.params[1] = SUB_SOUND_TORPEDOES;
    AkaoExec();
}

#define TIM_MAGIC 0x10
#define TIM_MODE_MASK 7
#define TIM_HAS_CLUT 8

typedef struct {
    /* 0x0 */ u16 magic;
    /* 0x2 */ u16 version;
    /* 0x4 */ u32 mode;
} SubTimHeader;

// The palette or the picture of a TIM file.
typedef struct {
    /* 0x00 */ u32 bnum; // the bytes of the block; with 4 or less it is empty
    /* 0x04 */ RECT rect;
    /* 0x0C */ u32 data[1];
} SubTimBlock;

// Sends a TIM file to the video memory and notes where its palette and its picture are.
void SubLoadTim(u8* buf, SubTimInfo* info) {
    u32 mode;
    RECT rect;

    if (((SubTimHeader*)buf)->magic != TIM_MAGIC) {
        return;
    }

    mode = ((SubTimHeader*)buf)->mode & TIM_MODE_MASK;
    info->mode = mode;

    if (((SubTimHeader*)buf)->mode & TIM_HAS_CLUT) {
        buf += sizeof(SubTimHeader);
        if (((SubTimBlock*)buf)->bnum >= 5) {
            rect.x = ((SubTimBlock*)buf)->rect.x;
            rect.y = ((SubTimBlock*)buf)->rect.y;
            rect.w = 0x100;
            rect.h = 1;
            LoadImage(&rect, ((SubTimBlock*)buf)->data);
            info->clut = getClut(((SubTimBlock*)buf)->rect.x, ((SubTimBlock*)buf)->rect.y);
            info->clutRect.x = rect.x;
            info->clutRect.y = rect.y;
            info->clutRect.w = rect.w;
            info->clutRect.h = rect.h;
        }
        buf += ((SubTimBlock*)buf)->bnum;
    } else {
        buf += sizeof(SubTimHeader);
    }

    if (((SubTimBlock*)buf)->bnum >= 5) {
        u16* tpage = &info->tpage;
        LoadImage(&((SubTimBlock*)buf)->rect, ((SubTimBlock*)buf)->data);
        *tpage = getTPage(mode & 3, 1, ((SubTimBlock*)buf)->rect.x, ((SubTimBlock*)buf)->rect.y);
        info->pixelRect.x = ((SubTimBlock*)buf)->rect.x;
        info->pixelRect.y = ((SubTimBlock*)buf)->rect.y;
        info->pixelRect.w = ((SubTimBlock*)buf)->rect.w;
        info->pixelRect.h = ((SubTimBlock*)buf)->rect.h;
    }
}

// Loads the pictures of the texts and of the instruments.
void SubLoadTextures(void) {
    SysCdromStartLoadLzs(g_SubTextTim.lba, g_SubTextTim.size, (u_long*)SUB_TIM_BUFFER, NULL);
    while (SystemCdromReadChain() != 0) {
    }
    SubLoadTim((u8*)SUB_TIM_BUFFER, &g_SubTextTimInfo);

    SysCdromStartLoadLzs(g_SubGaugeTim.lba, g_SubGaugeTim.size, (u_long*)SUB_TIM_BUFFER, NULL);
    while (SystemCdromReadChain() != 0) {
    }
    SubLoadTim((u8*)SUB_TIM_BUFFER, &g_SubGaugeTimInfo);
}

// Reads the file of a mission and turns its numbers into the units of the game.
void SubLoadLevel(u8 mission) {
    u32 depth;
    u32 level;

    if (mission < SUB_MISSIONS) {
        SystemLoadFileBySector(g_SubLevelFiles[mission * 2 + SUB_FILE_LBA],
                               g_SubLevelFiles[mission * 2 + SUB_FILE_SIZE], (u_long*)g_SubFloorDepths, NULL);
        while (SystemCdromReadChain() != 0) {
        }
    }
    SubInitWaypoints(g_SubWaypoints);
    SubInitEnemies(g_SubEnemyStarts);

    depth = g_SubMinDepth;
    if (depth >= SUB_DEPTH_STEPS) {
        depth = 0;
    }
    depth = SUB_CELLS_TO_POS(depth);
    g_SubMinDepth = depth;
    level = g_SubSeaLevel;
    if (level >= SUB_DEPTH_STEPS) {
        level = 0;
    }
    g_SubSeaLevel = level;
    g_SubPlayerSpec.life = (g_SubPlayerSpec.range << 12) / g_SubPlayerSpec.speed;
    g_SubEnemySpec.life = (g_SubEnemySpec.range << 12) / g_SubEnemySpec.speed;
}
