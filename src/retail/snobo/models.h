#ifndef RETAIL_SNOW_MODELS_H
#define RETAIL_SNOW_MODELS_H

// Numbers of the models that the code places. Those of the riders stand with their bodies, and the ones of the course
// in the tables of the segments. A sum of a name and a small number stands for the next models of the same kind.
#ifdef SNOW_SECOND_COURSE
enum {
    SNOW_MODEL_SHADOW = 0xAD,
    SNOW_MODEL_SIGN = 0xAE,
    SNOW_MODEL_FENCE_POST = 0xAF, // at both sides of the course, and the second kind of the signs
    SNOW_MODEL_MOOGLE = 0xB2, // three of them
    SNOW_MODEL_BALLOON = 0xB8, // four phases of its movement
    SNOW_MODEL_SNOWMAN = 0xBC, // and the three pieces it breaks into
    // Most racers are drawn with two models. For a runner the second one is the legs, which move.
    SNOW_MODEL_RUNNER = 0xC9,
    SNOW_MODEL_RUNNER_THROWN = 0xCA,
    SNOW_MODEL_LEGS = 0xCB, // five phases of a run
    SNOW_MODEL_LEGS_THROWN = 0xD0,
    // The menu of the ghosts calls these two "board" and "sleigh".
    SNOW_MODEL_SNOWBOARDER = 0xD1,
    SNOW_MODEL_SNOWBOARDER_2 = 0xD2,
    SNOW_MODEL_SNOWBOARDER_THROWN = 0xD3,
    SNOW_MODEL_SNOWBOARDER_THROWN_2 = 0xD4,
    SNOW_MODEL_STUCK = 0xD5, // legs in the snow, and two phases of their kicking
    SNOW_MODEL_AMBUSHER = 0xD8,
    SNOW_MODEL_AMBUSHER_2 = 0xD9,
    SNOW_MODEL_AMBUSHER_STAND = 0xDA,
    SNOW_MODEL_AMBUSHER_STAND_2 = 0xDB,
    SNOW_MODEL_SNOWBALL = 0xDC,
    SNOW_MODEL_HAT = 0xDD,
    SNOW_MODEL_MARK = 0xDE,
    SNOW_MODEL_SLEIGHER = 0xDF,
    SNOW_MODEL_SLEIGHER_2 = 0xE0,
    SNOW_MODEL_LOST_SLEIGH = 0xE1,
    SNOW_MODEL_LOST_BOARD = 0xE2,
    SNOW_MODEL_RUNNER_LEAVES = 0xE3, // never seen: SnowHiddenRacerRun replaces it at once
    SNOW_MODEL_RUNNER_LEAVES_2 = 0xE4,
    SNOW_MODEL_LEGS_STAND = 0xE5,
    SNOW_MODEL_HOPPER = 0xE6, // two of them
    SNOW_MODEL_ROLLER_LARGE = 0xE8,
    SNOW_MODEL_ROLLER = 0xE9,
    SNOW_MODEL_PILLAR = 0xF0,
    SNOW_MODEL_ICICLE_LARGE = 0xF1,
    SNOW_MODEL_ROCK_LARGE = 0xF2,
    SNOW_MODEL_ROCK = 0xF3,
    SNOW_MODEL_POST = 0xF4,
    SNOW_MODEL_FLYER = 0xF5,
    SNOW_MODEL_ICICLE = 0xF6,
    SNOW_MODEL_THIRD_GHOST = 0x118, // "? ? ?" in the menu
    SNOW_MODEL_THIRD_GHOST_2 = 0x119 // three phases
};
#else
enum {
    SNOW_MODEL_FENCE_POST = 0xE6, // at both sides of the course
    SNOW_MODEL_ROW_FLAG = 0xE7,
    SNOW_MODEL_MOOGLE = 0xEA, // three of them
    SNOW_MODEL_SIGN = 0xED,
    SNOW_MODEL_SIGN_2 = 0xEF,
    SNOW_MODEL_BALLOON = 0xF0, // four phases of its movement
    SNOW_MODEL_SNOWMAN = 0xF4, // and the three pieces it breaks into
    // Three trees, each with the part that flies on and the one that both sides of the split tree use.
    SNOW_MODEL_TREE_1 = 0xF8,
    SNOW_MODEL_TREE_2 = 0xFB,
    SNOW_MODEL_TREE_3 = 0xFE,
    SNOW_MODEL_ROCK_1 = 0x101,
    SNOW_MODEL_ROCK_2 = 0x102,
    SNOW_MODEL_PILLAR = 0x103,
    // A walker is a body and legs.
    SNOW_MODEL_WALKER = 0x104,
    SNOW_MODEL_WALKER_TURNED = 0x105, // after the first turn or a hit
    SNOW_MODEL_LEGS_STAND = 0x106, // and four more phases of a walk
    SNOW_MODEL_LEGS_JUMP = 0x10B,
    SNOW_MODEL_ICICLE = 0x10C,
    SNOW_MODEL_ICICLE_LARGE = 0x10D,
    SNOW_MODEL_BALL = 0x10E,
    SNOW_MODEL_ARCH = 0x10F,
    SNOW_MODEL_SHADOW = 0x110
};
#endif
#endif
