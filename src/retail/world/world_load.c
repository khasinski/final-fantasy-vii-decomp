//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

extern s32 g_WorldCharacterFiles[]; // pairs of sector and size
extern s32 g_WorldCharacterReady;
extern s32 g_WorldCharacterModel;
extern s32 g_WorldCharacterLoading;

void WmPcCharModelLoadFileCallback(void);

void WmLoadPcCharModelFile(s16 model) {
    if (!g_WorldCharacterLoading && WmAddMutexPriority(2)) {
        g_WorldCharacterReady = 0;
        SysCdromStartLoadLzs(g_WorldCharacterFiles[model * 2 + FILE_SECTOR],
                             g_WorldCharacterFiles[model * 2 + FILE_SIZE], WORLD_CHARACTER_FILE,
                             WmPcCharModelLoadFileCallback);
        SystemCdromReadChain();
        g_WorldCharacterLoading = 1;
    }
    g_WorldCharacterModel = model;
}
