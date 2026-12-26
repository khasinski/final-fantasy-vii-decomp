//! PSYQ=3.5
#include "common.h"

// DecDCTvlc reads the prefix length and the first result in one word.
// The 13-bit lookup can return two more run/level pairs in the next word.
typedef struct {
    u16 bits;
    u16 value;
} VlcEntry;

typedef struct {
    u16 bits;
    u16 first;
    u16 second;
    u16 third;
} VlcTriple;

// Every suffix of an exhausted prefix gives the same answer.
#define REP2(...) __VA_ARGS__, __VA_ARGS__
#define REP4(...) REP2(__VA_ARGS__), REP2(__VA_ARGS__)
#define REP8(...) REP4(__VA_ARGS__), REP4(__VA_ARGS__)
#define REP16(...) REP8(__VA_ARGS__), REP8(__VA_ARGS__)
#define REP32(...) REP16(__VA_ARGS__), REP16(__VA_ARGS__)
#define REP64(...) REP32(__VA_ARGS__), REP32(__VA_ARGS__)
#define REP128(...) REP64(__VA_ARGS__), REP64(__VA_ARGS__)
#define REP256(...) REP128(__VA_ARGS__), REP128(__VA_ARGS__)
#define REP512(...) REP256(__VA_ARGS__), REP256(__VA_ARGS__)
#define REP1024(...) REP512(__VA_ARGS__), REP512(__VA_ARGS__)
#define REP2048(...) REP1024(__VA_ARGS__), REP1024(__VA_ARGS__)

// DC coefficient size for each eight-bit prefix. Zero bits mark an invalid prefix.
VlcEntry g_DcLuma[256] = {
    REP64({2, 1}),
    REP64({2, 2}),
    REP32({3, 0}),
    REP32({3, 3}),
    REP32({3, 4}),
    REP16({4, 5}),
    REP8({5, 6}),
    REP4({6, 7}),
    REP2({7, 8}),
    REP2({0, 0}),
};

VlcEntry g_DcChroma[256] = {
    REP64({2, 0}),
    REP64({2, 1}),
    REP64({2, 2}),
    REP32({3, 3}),
    REP16({4, 4}),
    REP8({5, 5}),
    REP4({6, 6}),
    REP2({7, 7}),
    {8, 8},
    {0, 0},
};

// AC coefficients use a six-bit zero run and a signed ten-bit level.
// Escape introduces a literal. End of block switches the decoder back to DC.
#define RL(run, level) (((run) << 10) | ((level) & 0x3FF))
#define ESCAPE 0x7C1F
#define EOB 0xFE00

// THIRDn and SECONDn enumerate the remaining n bits in prefix order.
// Stop when the next code does not fit, at a marker, or after three results.
#define THIRD2(a, b) \
    REP2({11, a, b, 0}), \
    {13, a, b, EOB}, \
    {11, a, b, 0}

#define THIRD3(a, b) \
    REP4({10, a, b, 0}), \
    REP2({12, a, b, EOB}), \
    {13, a, b, RL(0, 1)}, \
    {13, a, b, RL(0, -1)}

#define THIRD4(a, b) \
    REP4({9, a, b, 0}), REP2({9, a, b, 0}), \
    {13, a, b, RL(1, 1)}, \
    {13, a, b, RL(1, -1)}, \
    REP4({11, a, b, EOB}), \
    REP2({12, a, b, RL(0, 1)}), \
    REP2({12, a, b, RL(0, -1)})

#define THIRD5(a, b) \
    REP8({8, a, b, 0}), \
    {13, a, b, RL(0, 2)}, \
    {13, a, b, RL(0, -2)}, \
    {13, a, b, RL(2, 1)}, \
    {13, a, b, RL(2, -1)}, \
    REP2({12, a, b, RL(1, 1)}), \
    REP2({12, a, b, RL(1, -1)}), \
    REP8({10, a, b, EOB}), \
    REP4({11, a, b, RL(0, 1)}), \
    REP4({11, a, b, RL(0, -1)})

#define THIRD6(a, b) \
    {7, a, b, 0}, \
    {13, a, b, ESCAPE}, \
    REP8({7, a, b, 0}), \
    {13, a, b, RL(0, 3)}, \
    {13, a, b, RL(0, -3)}, \
    {13, a, b, RL(4, 1)}, \
    {13, a, b, RL(4, -1)}, \
    {13, a, b, RL(3, 1)}, \
    {13, a, b, RL(3, -1)}, \
    REP2({12, a, b, RL(0, 2)}), \
    REP2({12, a, b, RL(0, -2)}), \
    REP2({12, a, b, RL(2, 1)}), \
    REP2({12, a, b, RL(2, -1)}), \
    REP4({11, a, b, RL(1, 1)}), \
    REP4({11, a, b, RL(1, -1)}), \
    REP16({9, a, b, EOB}), \
    REP8({10, a, b, RL(0, 1)}), \
    REP8({10, a, b, RL(0, -1)})

#define THIRD7(a, b) \
    REP2({6, a, b, 0}), \
    REP2({12, a, b, ESCAPE}), \
    REP4({6, a, b, 0}), \
    {13, a, b, RL(7, 1)}, \
    {13, a, b, RL(7, -1)}, \
    {13, a, b, RL(6, 1)}, \
    {13, a, b, RL(6, -1)}, \
    {13, a, b, RL(1, 2)}, \
    {13, a, b, RL(1, -2)}, \
    {13, a, b, RL(5, 1)}, \
    {13, a, b, RL(5, -1)}, \
    REP4({6, a, b, 0}), \
    REP2({12, a, b, RL(0, 3)}), \
    REP2({12, a, b, RL(0, -3)}), \
    REP2({12, a, b, RL(4, 1)}), \
    REP2({12, a, b, RL(4, -1)}), \
    REP2({12, a, b, RL(3, 1)}), \
    REP2({12, a, b, RL(3, -1)}), \
    REP4({11, a, b, RL(0, 2)}), \
    REP4({11, a, b, RL(0, -2)}), \
    REP4({11, a, b, RL(2, 1)}), \
    REP4({11, a, b, RL(2, -1)}), \
    REP8({10, a, b, RL(1, 1)}), \
    REP8({10, a, b, RL(1, -1)}), \
    REP32({8, a, b, EOB}), \
    REP16({9, a, b, RL(0, 1)}), \
    REP16({9, a, b, RL(0, -1)})

#define SECOND2(a) \
    REP2({11, a, 0, 0}), \
    {13, a, EOB, 0}, \
    {11, a, 0, 0}

#define SECOND4(a) \
    REP4({9, a, 0, 0}), REP2({9, a, 0, 0}), \
    {13, a, RL(1, 1), 0}, \
    {13, a, RL(1, -1), 0}, \
    REP4({11, a, EOB, 0}), \
    REP2({12, a, RL(0, 1), 0}), \
    REP2({12, a, RL(0, -1), 0})

#define SECOND5(a) \
    REP8({8, a, 0, 0}), \
    {13, a, RL(0, 2), 0}, \
    {13, a, RL(0, -2), 0}, \
    {13, a, RL(2, 1), 0}, \
    {13, a, RL(2, -1), 0}, \
    REP2({12, a, RL(1, 1), 0}), \
    REP2({12, a, RL(1, -1), 0}), \
    REP8({10, a, EOB, 0}), \
    THIRD2(a, RL(0, 1)), \
    THIRD2(a, RL(0, -1))

#define SECOND6(a) \
    {7, a, 0, 0}, \
    {13, a, ESCAPE, 0}, \
    REP8({7, a, 0, 0}), \
    {13, a, RL(0, 3), 0}, \
    {13, a, RL(0, -3), 0}, \
    {13, a, RL(4, 1), 0}, \
    {13, a, RL(4, -1), 0}, \
    {13, a, RL(3, 1), 0}, \
    {13, a, RL(3, -1), 0}, \
    REP2({12, a, RL(0, 2), 0}), \
    REP2({12, a, RL(0, -2), 0}), \
    REP2({12, a, RL(2, 1), 0}), \
    REP2({12, a, RL(2, -1), 0}), \
    THIRD2(a, RL(1, 1)), \
    THIRD2(a, RL(1, -1)), \
    REP16({9, a, EOB, 0}), \
    THIRD3(a, RL(0, 1)), \
    THIRD3(a, RL(0, -1))

#define SECOND7(a) \
    REP2({6, a, 0, 0}), \
    REP2({12, a, ESCAPE, 0}), \
    REP4({6, a, 0, 0}), \
    {13, a, RL(7, 1), 0}, \
    {13, a, RL(7, -1), 0}, \
    {13, a, RL(6, 1), 0}, \
    {13, a, RL(6, -1), 0}, \
    {13, a, RL(1, 2), 0}, \
    {13, a, RL(1, -2), 0}, \
    {13, a, RL(5, 1), 0}, \
    {13, a, RL(5, -1), 0}, \
    REP4({6, a, 0, 0}), \
    REP2({12, a, RL(0, 3), 0}), \
    REP2({12, a, RL(0, -3), 0}), \
    REP2({12, a, RL(4, 1), 0}), \
    REP2({12, a, RL(4, -1), 0}), \
    REP2({12, a, RL(3, 1), 0}), \
    REP2({12, a, RL(3, -1), 0}), \
    THIRD2(a, RL(0, 2)), \
    THIRD2(a, RL(0, -2)), \
    THIRD2(a, RL(2, 1)), \
    THIRD2(a, RL(2, -1)), \
    THIRD3(a, RL(1, 1)), \
    THIRD3(a, RL(1, -1)), \
    REP32({8, a, EOB, 0}), \
    THIRD4(a, RL(0, 1)), \
    THIRD4(a, RL(0, -1))

#define SECOND8(a) \
    REP4({5, a, 0, 0}), \
    REP4({11, a, ESCAPE, 0}), \
    {13, a, RL(2, 2), 0}, \
    {13, a, RL(2, -2), 0}, \
    {13, a, RL(9, 1), 0}, \
    {13, a, RL(9, -1), 0}, \
    {13, a, RL(0, 4), 0}, \
    {13, a, RL(0, -4), 0}, \
    {13, a, RL(8, 1), 0}, \
    {13, a, RL(8, -1), 0}, \
    REP2({12, a, RL(7, 1), 0}), \
    REP2({12, a, RL(7, -1), 0}), \
    REP2({12, a, RL(6, 1), 0}), \
    REP2({12, a, RL(6, -1), 0}), \
    REP2({12, a, RL(1, 2), 0}), \
    REP2({12, a, RL(1, -2), 0}), \
    REP2({12, a, RL(5, 1), 0}), \
    REP2({12, a, RL(5, -1), 0}), \
    REP8({5, a, 0, 0}), \
    THIRD2(a, RL(0, 3)), \
    THIRD2(a, RL(0, -3)), \
    THIRD2(a, RL(4, 1)), \
    THIRD2(a, RL(4, -1)), \
    THIRD2(a, RL(3, 1)), \
    THIRD2(a, RL(3, -1)), \
    THIRD3(a, RL(0, 2)), \
    THIRD3(a, RL(0, -2)), \
    THIRD3(a, RL(2, 1)), \
    THIRD3(a, RL(2, -1)), \
    THIRD4(a, RL(1, 1)), \
    THIRD4(a, RL(1, -1)), \
    REP64({7, a, EOB, 0}), \
    THIRD5(a, RL(0, 1)), \
    THIRD5(a, RL(0, -1))

#define SECOND9(a) \
    REP8({4, a, 0, 0}), \
    REP8({10, a, ESCAPE, 0}), \
    REP2({12, a, RL(2, 2), 0}), \
    REP2({12, a, RL(2, -2), 0}), \
    REP2({12, a, RL(9, 1), 0}), \
    REP2({12, a, RL(9, -1), 0}), \
    REP2({12, a, RL(0, 4), 0}), \
    REP2({12, a, RL(0, -4), 0}), \
    REP2({12, a, RL(8, 1), 0}), \
    REP2({12, a, RL(8, -1), 0}), \
    THIRD2(a, RL(7, 1)), \
    THIRD2(a, RL(7, -1)), \
    THIRD2(a, RL(6, 1)), \
    THIRD2(a, RL(6, -1)), \
    THIRD2(a, RL(1, 2)), \
    THIRD2(a, RL(1, -2)), \
    THIRD2(a, RL(5, 1)), \
    THIRD2(a, RL(5, -1)), \
    {13, a, RL(13, 1), 0}, \
    {13, a, RL(13, -1), 0}, \
    {13, a, RL(0, 6), 0}, \
    {13, a, RL(0, -6), 0}, \
    {13, a, RL(12, 1), 0}, \
    {13, a, RL(12, -1), 0}, \
    {13, a, RL(11, 1), 0}, \
    {13, a, RL(11, -1), 0}, \
    {13, a, RL(3, 2), 0}, \
    {13, a, RL(3, -2), 0}, \
    {13, a, RL(1, 3), 0}, \
    {13, a, RL(1, -3), 0}, \
    {13, a, RL(0, 5), 0}, \
    {13, a, RL(0, -5), 0}, \
    {13, a, RL(10, 1), 0}, \
    {13, a, RL(10, -1), 0}, \
    THIRD3(a, RL(0, 3)), \
    THIRD3(a, RL(0, -3)), \
    THIRD3(a, RL(4, 1)), \
    THIRD3(a, RL(4, -1)), \
    THIRD3(a, RL(3, 1)), \
    THIRD3(a, RL(3, -1)), \
    THIRD4(a, RL(0, 2)), \
    THIRD4(a, RL(0, -2)), \
    THIRD4(a, RL(2, 1)), \
    THIRD4(a, RL(2, -1)), \
    THIRD5(a, RL(1, 1)), \
    THIRD5(a, RL(1, -1)), \
    REP128({6, a, EOB, 0}), \
    THIRD6(a, RL(0, 1)), \
    THIRD6(a, RL(0, -1))

#define SECOND10(a) \
    REP16({3, a, 0, 0}), \
    REP16({9, a, ESCAPE, 0}), \
    THIRD2(a, RL(2, 2)), \
    THIRD2(a, RL(2, -2)), \
    THIRD2(a, RL(9, 1)), \
    THIRD2(a, RL(9, -1)), \
    THIRD2(a, RL(0, 4)), \
    THIRD2(a, RL(0, -4)), \
    THIRD2(a, RL(8, 1)), \
    THIRD2(a, RL(8, -1)), \
    THIRD3(a, RL(7, 1)), \
    THIRD3(a, RL(7, -1)), \
    THIRD3(a, RL(6, 1)), \
    THIRD3(a, RL(6, -1)), \
    THIRD3(a, RL(1, 2)), \
    THIRD3(a, RL(1, -2)), \
    THIRD3(a, RL(5, 1)), \
    THIRD3(a, RL(5, -1)), \
    REP2({12, a, RL(13, 1), 0}), \
    REP2({12, a, RL(13, -1), 0}), \
    REP2({12, a, RL(0, 6), 0}), \
    REP2({12, a, RL(0, -6), 0}), \
    REP2({12, a, RL(12, 1), 0}), \
    REP2({12, a, RL(12, -1), 0}), \
    REP2({12, a, RL(11, 1), 0}), \
    REP2({12, a, RL(11, -1), 0}), \
    REP2({12, a, RL(3, 2), 0}), \
    REP2({12, a, RL(3, -2), 0}), \
    REP2({12, a, RL(1, 3), 0}), \
    REP2({12, a, RL(1, -3), 0}), \
    REP2({12, a, RL(0, 5), 0}), \
    REP2({12, a, RL(0, -5), 0}), \
    REP2({12, a, RL(10, 1), 0}), \
    REP2({12, a, RL(10, -1), 0}), \
    THIRD4(a, RL(0, 3)), \
    THIRD4(a, RL(0, -3)), \
    THIRD4(a, RL(4, 1)), \
    THIRD4(a, RL(4, -1)), \
    THIRD4(a, RL(3, 1)), \
    THIRD4(a, RL(3, -1)), \
    THIRD5(a, RL(0, 2)), \
    THIRD5(a, RL(0, -2)), \
    THIRD5(a, RL(2, 1)), \
    THIRD5(a, RL(2, -1)), \
    THIRD6(a, RL(1, 1)), \
    THIRD6(a, RL(1, -1)), \
    REP256({5, a, EOB, 0}), \
    THIRD7(a, RL(0, 1)), \
    THIRD7(a, RL(0, -1))

// The first 32 zero entries tell DecDCTvlc to drop eight zero bits and use CF2.
VlcTriple LIBPRESS_TABLE_CF_DVLC[8192] = {
    REP32({0, 0, 0, 0}),
    {13, RL(0, 11), 0, 0},
    {13, RL(0, -11), 0, 0},
    {13, RL(8, 2), 0, 0},
    {13, RL(8, -2), 0, 0},
    {13, RL(4, 3), 0, 0},
    {13, RL(4, -3), 0, 0},
    {13, RL(0, 10), 0, 0},
    {13, RL(0, -10), 0, 0},
    {13, RL(2, 4), 0, 0},
    {13, RL(2, -4), 0, 0},
    {13, RL(7, 2), 0, 0},
    {13, RL(7, -2), 0, 0},
    {13, RL(21, 1), 0, 0},
    {13, RL(21, -1), 0, 0},
    {13, RL(20, 1), 0, 0},
    {13, RL(20, -1), 0, 0},
    {13, RL(0, 9), 0, 0},
    {13, RL(0, -9), 0, 0},
    {13, RL(19, 1), 0, 0},
    {13, RL(19, -1), 0, 0},
    {13, RL(18, 1), 0, 0},
    {13, RL(18, -1), 0, 0},
    {13, RL(1, 5), 0, 0},
    {13, RL(1, -5), 0, 0},
    {13, RL(3, 3), 0, 0},
    {13, RL(3, -3), 0, 0},
    {13, RL(0, 8), 0, 0},
    {13, RL(0, -8), 0, 0},
    {13, RL(6, 2), 0, 0},
    {13, RL(6, -2), 0, 0},
    {13, RL(17, 1), 0, 0},
    {13, RL(17, -1), 0, 0},
    SECOND2(RL(16, 1)),
    SECOND2(RL(16, -1)),
    SECOND2(RL(5, 2)),
    SECOND2(RL(5, -2)),
    SECOND2(RL(0, 7)),
    SECOND2(RL(0, -7)),
    SECOND2(RL(2, 3)),
    SECOND2(RL(2, -3)),
    SECOND2(RL(1, 4)),
    SECOND2(RL(1, -4)),
    SECOND2(RL(15, 1)),
    SECOND2(RL(15, -1)),
    SECOND2(RL(14, 1)),
    SECOND2(RL(14, -1)),
    SECOND2(RL(4, 2)),
    SECOND2(RL(4, -2)),
    REP128({6, ESCAPE, 0, 0}),
    SECOND5(RL(2, 2)),
    SECOND5(RL(2, -2)),
    SECOND5(RL(9, 1)),
    SECOND5(RL(9, -1)),
    SECOND5(RL(0, 4)),
    SECOND5(RL(0, -4)),
    SECOND5(RL(8, 1)),
    SECOND5(RL(8, -1)),
    SECOND6(RL(7, 1)),
    SECOND6(RL(7, -1)),
    SECOND6(RL(6, 1)),
    SECOND6(RL(6, -1)),
    SECOND6(RL(1, 2)),
    SECOND6(RL(1, -2)),
    SECOND6(RL(5, 1)),
    SECOND6(RL(5, -1)),
    SECOND4(RL(13, 1)),
    SECOND4(RL(13, -1)),
    SECOND4(RL(0, 6)),
    SECOND4(RL(0, -6)),
    SECOND4(RL(12, 1)),
    SECOND4(RL(12, -1)),
    SECOND4(RL(11, 1)),
    SECOND4(RL(11, -1)),
    SECOND4(RL(3, 2)),
    SECOND4(RL(3, -2)),
    SECOND4(RL(1, 3)),
    SECOND4(RL(1, -3)),
    SECOND4(RL(0, 5)),
    SECOND4(RL(0, -5)),
    SECOND4(RL(10, 1)),
    SECOND4(RL(10, -1)),
    SECOND7(RL(0, 3)),
    SECOND7(RL(0, -3)),
    SECOND7(RL(4, 1)),
    SECOND7(RL(4, -1)),
    SECOND7(RL(3, 1)),
    SECOND7(RL(3, -1)),
    SECOND8(RL(0, 2)),
    SECOND8(RL(0, -2)),
    SECOND8(RL(2, 1)),
    SECOND8(RL(2, -1)),
    SECOND9(RL(1, 1)),
    SECOND9(RL(1, -1)),
    REP2048({2, EOB, 0, 0}),
    SECOND10(RL(0, 1)),
    SECOND10(RL(0, -1)),
};

// Nine further bits suffice for the long codes. Each pair of prefixes differs
// only in the sign bit. The bit counts here exclude the eight skipped zeros.
#define LONG9(r, v) {9, RL(r, v)}, {9, RL(r, -(v))}
#define LONG8(r, v) REP2({8, RL(r, v)}), REP2({8, RL(r, -(v))})
#define LONG7(r, v) REP4({7, RL(r, v)}), REP4({7, RL(r, -(v))})
#define LONG6(r, v) REP8({6, RL(r, v)}), REP8({6, RL(r, -(v))})
VlcEntry LIBPRESS_TABLE_CF2_DVLC[512] = {
    REP32({0, 0}),
    LONG9(1, 18),
    LONG9(1, 17),
    LONG9(1, 16),
    LONG9(1, 15),
    LONG9(6, 3),
    LONG9(16, 2),
    LONG9(15, 2),
    LONG9(14, 2),
    LONG9(13, 2),
    LONG9(12, 2),
    LONG9(11, 2),
    LONG9(31, 1),
    LONG9(30, 1),
    LONG9(29, 1),
    LONG9(28, 1),
    LONG9(27, 1),
    LONG8(0, 40),
    LONG8(0, 39),
    LONG8(0, 38),
    LONG8(0, 37),
    LONG8(0, 36),
    LONG8(0, 35),
    LONG8(0, 34),
    LONG8(0, 33),
    LONG8(0, 32),
    LONG8(1, 14),
    LONG8(1, 13),
    LONG8(1, 12),
    LONG8(1, 11),
    LONG8(1, 10),
    LONG8(1, 9),
    LONG8(1, 8),
    LONG7(0, 31),
    LONG7(0, 30),
    LONG7(0, 29),
    LONG7(0, 28),
    LONG7(0, 27),
    LONG7(0, 26),
    LONG7(0, 25),
    LONG7(0, 24),
    LONG7(0, 23),
    LONG7(0, 22),
    LONG7(0, 21),
    LONG7(0, 20),
    LONG7(0, 19),
    LONG7(0, 18),
    LONG7(0, 17),
    LONG7(0, 16),
    LONG6(10, 2),
    LONG6(9, 2),
    LONG6(5, 3),
    LONG6(3, 4),
    LONG6(2, 5),
    LONG6(1, 7),
    LONG6(1, 6),
    LONG6(0, 15),
    LONG6(0, 14),
    LONG6(0, 13),
    LONG6(0, 12),
    LONG6(26, 1),
    LONG6(25, 1),
    LONG6(24, 1),
    LONG6(23, 1),
    LONG6(22, 1),
};
