#ifndef MAGIC_PHOENIX_WORK_H
#define MAGIC_PHOENIX_WORK_H

// In the scratchpad.
typedef struct {
    SVECTOR point;
    VECTOR world;
    MATRIX matrix;
    s32 flag;
} MagicWork;

#define BURST_SPARKS 100

typedef struct {
    SVECTOR pos;
    SVECTOR velocity;
    s32 scale;
} MagicBurstSpark;

extern MagicBurstSpark* g_MagicBurst;

#endif
