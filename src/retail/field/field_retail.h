#ifndef FIELD_RETAIL_H
#define FIELD_RETAIL_H
// Options of the FIELD sources of the demos for the retail game.
#define RETAIL_GAME
#ifndef RETAIL_JP
// Since the international release the exits of a map can have arrows, and the camera keeps the place of the player on
// the screen for the script commands.
#define FIELD_EXIT_ARROWS
#define FIELD_PLAYER_SCREEN_POS
#endif

#include <game.h>
#include "field/field_private.h"

#endif
