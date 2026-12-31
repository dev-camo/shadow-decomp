#ifndef GAME_GADGET_CLUMPATTRIBUTE_H
#define GAME_GADGET_CLUMPATTRIBUTE_H

#include "Game/System/WorldIndex.h"

struct RpClump;

/* What the user data "ATTR_WORLDPARM" of a model says: the world that the model is drawn in. The
 * enumeration and its names, which are those of the world table's entries, are inferred: the PS2
 * release (SLUS-21261) keeps the value in one byte (0x2E9390). */
enum WorldParm {
    WORLD_PARM_NONE, /* the model does not say it; it is drawn like WORLD_PARM_O */
    WORLD_PARM_O,
    WORLD_PARM_OW,
    WORLD_PARM_OL,
    WORLD_PARM_OS,
    WORLD_PARM_D,
    WORLD_PARM_AF,
    WORLD_PARM_A,
    WORLD_PARM_K,
    WORLD_PARM_G,
    WORLD_PARM_GL,
    WORLD_PARM_M,
    WORLD_PARM_N,
    WORLD_PARM_13 /* like WORLD_PARM_N; no known model has it */
};

/* The names of the functions are inferred. clump must not be null. */

/* The entry of the land manager's world table that parm stands for. parm is not checked. */
WorldIndex GetWorldIndex(WorldParm parm);
/* The user data "ATTR_WORLDPARM" of the first of clump's atomics that has it. */
WorldParm GetClumpWorldParm(RpClump *clump);
/* Turns off the lighting of the geometries of clump whose user data "ATTR_OBJPARM" has bit 0
 * set. */
void ApplyClumpObjParm(RpClump *clump);

#endif
