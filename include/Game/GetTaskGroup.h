#ifndef GAME_GETTASKGROUP_H
#define GAME_GETTASKGROUP_H

#include "Game/UnkTaskGroup_801D0A78.h"

/* The task group accessor, in a header of its own: with this compiler the creator's function-local
 * statics are emitted in every file that includes it, used or not (observed), so only its callers
 * include it. */

/* The task group object (name inferred): a function-local static, constructed and registered for
 * destruction on the first call. The creator is an external inline function, so the group and its
 * guard are weak objects; the original's are global-looking objects at USA (GUPE8P) 0x8057D834 and
 * 0x805EE7B8 in the symbol map.
 * Matching workaround: this helper is inferred. Under the project's inline depth of 1, an inline
 * function whose body calls another inline function is not expanded. The original calls
 * GetTaskGroup out of line at all eight call sites (USA (GUPE8P) 0x800D51C0 in RainEffect::Create,
 * 0x80178374, 0x801C9818, 0x801CE8E4, 0x801E5AF8 and three in Game/PJSCameraTask.cpp), and its
 * linked weak copy (0x800D51EC) directly follows RainEffect::Create, its caller there, with the
 * construction expanded in it. Revisit when the original form of the accessor is known. */
inline UnkTaskGroup_801D0A78 *CreateTaskGroup() {
    static UnkTaskGroup_801D0A78 s_group;
    return &s_group;
}

/* The task group, constructed on first use (name from the existing symbol map, inferred). */
inline UnkTaskGroup_801D0A78 *GetTaskGroup() {
    if (lbl_805EE558 == 0) {
        lbl_805EE558 = CreateTaskGroup();
    }
    return lbl_805EE558;
}

#endif
