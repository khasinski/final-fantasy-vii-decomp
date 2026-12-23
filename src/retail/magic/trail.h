#ifndef RETAIL_MAGIC_TRAIL_H
#define RETAIL_MAGIC_TRAIL_H

// The latest points of something that moves, oldest first.
typedef struct {
    s32 write;
    s32 read;
    s32 count;
    s32 length;
    s32 last; // index of the newest point
    s32 previous;
    SVECTOR* points[20];
} MagicTrail;

void MagicTrailPush(MagicTrail* trail, SVECTOR* point);

#endif
