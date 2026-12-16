#ifndef GAME_FN_80177F38_H
#define GAME_FN_80177F38_H

#include "Game/Vibration.h"

/* Returns the vibration manager, a function-local static object that is constructed and has its
 * destructor registered on the first call (placeholder name; behaviour from the body). */
extern "C" Vibration::Manager *fn_80177F38(void);

#endif
