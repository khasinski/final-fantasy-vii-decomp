//! PSYQ=3.5 O=1 G=8 COMM=true
#include "wipe.h"

void GuideInitWipe2D(void) {
    GuideSprite* sprite;
    s16 i;

    if (g_WipeState == WIPE_NONE) {
        printf("2D S WipeBuff Init\n");
        g_Wipe2D = malloc(0x4380);
        if (!g_Wipe2D) {
            printf("...ERROR!\n");
            g_WipeState = WIPE_NONE;
            return;
        }
        g_WipeState = 0;
    }
    sprite = g_Wipe2D;
    for (i = 0; i < 4; i++) {
        sprite->attribute = 0x02000000;
        sprite->tpage = (i & 2) * 8 + 8 + (i & 1) * 4;
        sprite->x = (i & 1) * 256 - 256;
        sprite->y = -120;
        sprite->width = 256;
        sprite->height = 256;
        sprite->u = 0;
        sprite->v = 0;
        sprite->r = sprite->g = sprite->b = 128;
        sprite->scaleX = ONE;
        sprite->scaleY = ONE;
        sprite->rotate = 0;
        sprite->centerX = 0;
        sprite->centerY = 0;
        sprite++;
    }
}

void GuideDrawWipe2D(s32 page, u16 depth) {
    GuideSprite* sprite;

    if (g_WipeState == WIPE_NONE) {
        return;
    }
    if (page) {
        sprite = &g_Wipe2D[2];
    } else {
        sprite = g_Wipe2D;
    }
    GsSortSprite(sprite, &g_OrderingTables[g_Buffer], depth);
    GsSortSprite(sprite + 1, &g_OrderingTables[g_Buffer], depth);
}
