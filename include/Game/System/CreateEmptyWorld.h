#ifndef GAME_SYSTEM_CREATEEMPTYWORLD_H
#define GAME_SYSTEM_CREATEEMPTYWORLD_H

#include "rw/rpworld.h"

/* Creates an empty world whose box reaches 10^7 units from the origin in each direction. The bounds
 * are integers: the PS2 release (SLUS-21261) converts them when it runs (0x46AE28 and 0x4692C0).
 * Matching workaround: an inferred inline function (name inferred), of which no copy is known. The
 * constructor of CLIGHT and the land manager's CreateWorlds contain the same statements
 * (USA (GUPE8P) 0x80048804 and 0x80046CFC; also in the North American Xbox release, 0x1C93C and
 * 0x1B260), and CreateWorlds, short as it is, stays a call in the land manager's constructor
 * (0x8004765C), which the compiler does only to a function that contains a call that could be
 * expanded as well. Revisit when a release with a copy turns up. */
inline RpWorld *CreateEmptyWorld() {
    RwBBox box;
    box.inf.x = box.inf.y = box.inf.z = -10000000;
    box.sup.x = box.sup.y = box.sup.z = 10000000;
    return RpWorldCreate(&box);
}

#endif
