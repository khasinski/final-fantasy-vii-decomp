#ifndef KAWAI_H
#define KAWAI_H

// Effects of the KAWAI opcode, in the order of kawai_ops.
typedef enum {
    KAWAI_NONE = -1,
    KAWAI_EYES_MOUTH,
    KAWAI_TRANSPARENCY,
    KAWAI_COLOR,
    KAWAI_CUSTOM_LIGHT,
    KAWAI_COLOR_BELOW_LEVEL,
    KAWAI_LIGHTING,
    KAWAI_COLOR_FADE,
    KAWAI_CUSTOM_LIGHTING,
    KAWAI_COLOR_FADE_BELOW_LEVEL,
    KAWAI_SPLASH,
    KAWAI_PART_ATTRIBUTE,
    KAWAI_COLOR_GRADIENT,
    KAWAI_CLIP_PLANE,
    KAWAI_POINT_LIGHT,
} KawaiType;

// Last parameter of KAWAI_COLOR, KAWAI_COLOR_FADE and KawaiLightModel: also the packets that are in no ordering table.
#define KAWAI_LIGHT_ALL 1

// What the bone transforms apply besides the rotation of the bones, taken from the first word of the scratchpad.
#define KAWAI_MOVE_BONES 1  // the translations of the animation
#define KAWAI_PLACE_MODEL 2 // the rotation and the position of the model

#endif
