#ifndef GAME_FN_8025D280_H
#define GAME_FN_8025D280_H

#include <dolphin/types.h>

extern "C" {
/* Returns the bit that records event movie eventId in the save data's set of watched movies
 * (tested with fn_80174424), or -1 when the movie has none (meaning inferred from its callers in
 * Game/StageMovie.cpp and Game/fn_80342E90.cpp). */
int fn_8025D280(s32 eventId);
}

#endif
