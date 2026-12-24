#ifndef RETAIL_MAGIC_SCREEN_WAVE_H
#define RETAIL_MAGIC_SCREEN_WAVE_H

// The model of a wave in the middle of the screen, wherever the camera looks (daionpa, jammer2, osen). The first
// release puts it higher instead of moving the centre of the projection.
#ifdef RETAIL_JP
#define WAVE_TILT 0x420
#define WAVE_Y -400
#else
#define WAVE_TILT 0x400
#define WAVE_Y 0
#endif

#endif
