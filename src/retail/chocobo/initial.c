#include "chocobo_retail.h"

const SVECTOR g_ChocoboZeroRot = {0, 0, 0, 0};
const VECTOR g_ChocoboInitPos = {0, 400, 488, 0};
const RECT g_ChocoboClearRect = {0, 0, 320, 480};
const RECT g_ChocoboTextureRect = {384, 0, 256, 256};
const RECT g_ChocoboBackgroundRect = {320, 256, 384, 256};

// No code of any release reads these four bytes, so the type is a guess. They stand where the constants of track.c
// would be: between those of load.c and racer.c.
const s16 g_ChocoboUnusedRodata[2] = {0, 2};
