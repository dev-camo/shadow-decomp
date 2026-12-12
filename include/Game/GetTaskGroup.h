#ifndef GAME_GETTASKGROUP_H
#define GAME_GETTASKGROUP_H

#include "Game/UnkTaskGroup_801D0A78.h"

/* MWCC emits the creator's statics in every file that includes this header, even without a
 * call to GetTaskGroup. RainEffect supplies the linked copies. */

/* The task group (name inferred) is constructed and registered for destruction on first use.
 * In USA (GUPE8P), the 12-byte registration record at 0x8057D828 precedes the 12-byte group at
 * 0x8057D834. The guard at 0x805EE7B8 occupies one byte. The cached pointer at 0x805EE558
 * belongs to PlayerControlBukuu.cpp.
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
