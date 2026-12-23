#ifndef RETAIL_MAGIC_GTE_STDP_H
#define RETAIL_MAGIC_GTE_STDP_H

// The depth cue of the last vertex, as RotTransPers3 gives it.
#define gte_stdp(r1)                                                                                                   \
    {                                                                                                                  \
        __asm__ volatile("move  $12,%0" : : "r"(r1) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("swc2  $8,0($12)" : : : "$12", "$13", "$14", "$15", "memory");                                \
    }

#endif
