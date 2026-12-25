#include <game.h>

typedef struct {
    s16 numFrames;
    s16 numPartLists;
    // s32 partLists[numPartLists]: offsets from the start of the animation
    // SpriteFrame frames[numFrames]
} SpriteAnim;

typedef struct {
    u8 pad;
    u8 delay;
    s16 partList;
    s16 originY;
    s16 originX;
} SpriteFrame;

// Looks up frame `index` of an animation: leaves its header and part list in the globals and returns the
// number of parts.
s32 SysGetSpriteFrame(void* anim, s32 index) {
    register SpriteFrame* frame asm("$6");
    register s32* parts asm("$7");
    register s32 offset asm("$2");
    register s32 listSize asm("$3");

    listSize = ((SpriteAnim*)anim)->numPartLists;
    offset = index * sizeof(SpriteFrame);
    listSize *= sizeof(s32);
    frame = (SpriteFrame*)(offset + listSize);
    frame = (SpriteFrame*)((s32)frame + (s32)anim);
    frame = (SpriteFrame*)((s32)frame + sizeof(SpriteAnim));
    offset = frame->partList;
    offset *= sizeof(s32);
    parts = (s32*)(offset + (s32)anim);
    parts = (s32*)parts[1];
    parts = (s32*)((s32)parts + (s32)anim);
    offset = *parts++;
    g_SpriteFrameHeader = (u8*)frame;
    g_SpriteFrameParts = (u8*)parts;
    return offset;
}
