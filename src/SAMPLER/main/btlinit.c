//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include "main/main_private.h"

#define TIM_HAS_CLUT 8

// A TIM file. If it has a CLUT, that is the first block and the picture is a second one
typedef struct {
    u32 id;
    u32 mode;
    u32 blockSize; // in bytes, from this field on
    RECT rect;
    u_long data[1];
} TimFile;

// Sends a TIM to VRAM
void SysLoadUncompressImg(u8* tim) {
    TimFile* file = (TimFile*)tim;

    if (file->mode & TIM_HAS_CLUT) {
        LoadImage(&file->rect, file->data);
        // from blockSize on, the fields are now those of the picture
        file = (TimFile*)((u8*)file + ((file->blockSize >> 2) << 2));
    }
    LoadImage(&file->rect, file->data);
}

void SysLoadDrawSync(void) { DrawSync(0); }
