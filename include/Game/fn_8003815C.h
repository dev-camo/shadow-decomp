#ifndef GAME_FN_8003815C_H
#define GAME_FN_8003815C_H

#include <rw/rpworld.h>

extern "C" {
/* Stores a float constant in a static word (lbl_805EE0E4) and, when clump is not null, calls
 * fn_80039030 for every atomic of clump (fn_80456C54) (behaviour from its body; the purpose of
 * the callback is not recovered). */
void fn_8003815C(RpClump *clump);
}

#endif
