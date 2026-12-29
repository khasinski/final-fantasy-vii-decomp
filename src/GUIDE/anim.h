#ifndef GUIDE_ANIM_H
#define GUIDE_ANIM_H

#include "guide.h"
#include <libgpu.h>
#include <libgs.h>

// One sprite of a picture
typedef struct {
    s16 x, y;
    s32 pad04;
    GuideSprite sprite;
} AnimSprite;

// A picture: the sprites follow the count
typedef struct {
    s32 count;
    AnimSprite sprites[1];
} AnimPicture;

typedef struct {
    u16 picture;
    u8 time;
    u8 pad03;
    s16 x, y;
} AnimFrame;

// An animation file: after the frames come the pictures
typedef struct {
    s32 id;
    u16 pictureCount;
    u16 frameCount;
    AnimFrame frames[1];
} AnimFile;

typedef enum { ANIM_ONCE, ANIM_LOOP, ANIM_ONCE_AND_STOP, ANIM_REVERSE } AnimMode;

typedef struct GuideAnim {
    AnimFile* file;
    AnimPicture* pictures[50];
    AnimFrame* frames;
    s16 pictureCount;
    s16 frameCount;
    s16 picture;
    s16 frame;
    u16 priority;
    s16 x, y;
    u8 time;
    s16 wait;
    s16 padE2;
    s16 brightness; // -1 keeps the colors of the file
    s16 ticks;
    s32 padE8[2];
    void (*draw)(struct GuideAnim*);
    void (*drawScaled)(struct GuideAnim*, AnimSprite*, s32, s32, s32, s32, s32, s32);
    void (*move)(struct GuideAnim*, s32, s32);
    void (*advance)(struct GuideAnim*, s32);
    void (*setFrame)(struct GuideAnim*, s32);
    void (*setPalette)(struct GuideAnim*, s32, s32);
    void (*setTexture)(struct GuideAnim*, s32);
    void (*replaceTexture)(struct GuideAnim*, s32, s32);
} GuideAnim;

void GsSortSprite(GuideSprite* sprite, GsOT* table, u16 depth);
void GsSortFastSprite(GuideSprite* sprite, GsOT* table, u16 depth);
void GuideInitAnim(GuideAnim* anim, AnimFile* file);

extern GsOT g_OrderingTables[2];
extern s32 g_Buffer;

#endif
