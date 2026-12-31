#ifndef GAME_SYSTEM_MEMORYFUNCTIONS_H
#define GAME_SYSTEM_MEMORYFUNCTIONS_H

#include "rw/rwcore.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Creates a heap in the free part of the main memory and fills functions with the functions that
 * RenderWare, and through it the game, allocates memory with. Returns TRUE. */
RwBool psGetMemoryFunctions(RwMemoryFunctions *functions);

#ifndef VERSION_GUPE8P
/* Japan (GUPJ8P) and PAL (GUPP8P): begin and end the critical region that guards the heap and the
 * lists of tasks. The functions of the C library that they call do nothing in this program
 * (critical_regions.gamecube.c), so the flag s_inCriticalRegion is the only guard: while it is set,
 * BeginCriticalRegion reports that it waits, again and again. EndCriticalRegion reports a region
 * that nobody has begun. The names are inferred from the reports. */
void BeginCriticalRegion(void);
void EndCriticalRegion(void);
#endif

#ifdef __cplusplus
}
#endif

#endif
