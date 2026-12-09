#ifndef GAME_FN_801B982C_H
#define GAME_FN_801B982C_H

#include "Game/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* Three motion indices (placeholder name; meaning inferred from Unk801B8828::fn_801B982C). */
struct UnkCarMotions_804CE270 {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ u32 field_0x4;
    /* 0x8 */ u32 field_0x8;
};
CHECK_SIZEOF(UnkCarMotions_804CE270, 0xC);

/* The resources that all car types share (placeholder name; the class has no RTTI). It has one
 * instance (Sonicteam::System::Singleton: Game/TVehicleCar.cpp, its first user, holds the
 * accessor, and the accessor's static pointer comes after the guard and the object in that file's
 * .sbss, USA (GUPE8P) 0x805EF840, as Game/Singleton.h describes). */
class Unk801B8828 {
  public:
    /* Clears m_loaded. */
    Unk801B8828();
    /* Unless m_loaded is set, adds the resources 0x64 and 0x5E to the resource list
     * (fn_8006B50C), sets m_loaded and returns true; otherwise returns false. m_loaded is a request
     * latch: it records that the two were added to the list, not that they are loaded, and nothing
     * here checks that they are. */
    bool fn_801B98F0();
    /* Clears the request latch; nothing is removed from the resource list. */
    void fn_801B98E4();
    /* Returns the three motions of slot (0 to 5) for the car move's index (0 to 3; neither is
     * checked) from a table, each offset by the motion data of resource 0x5E for index 3 and of
     * resource 0x64 otherwise. The result is a static object that the next call overwrites.
     * Unchecked: the resource manager (fn_800122D4) must exist, and the resource is not checked
     * to be loaded. */
    const UnkCarMotions_804CE270 *fn_801B982C(int index, int slot);

    /* Set by fn_801B98F0 once it has requested the resources (name inferred). */
    /* 0x0 */ bool m_loaded;
};
CHECK_SIZEOF(Unk801B8828, 0x1);

/* The accessor of the one instance (placeholder name). */
typedef Sonicteam::System::Singleton<Unk801B8828, Sonicteam::System::CreateStatic<Unk801B8828> >
    UnkCarResources;

#endif
