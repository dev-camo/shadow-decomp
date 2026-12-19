#ifndef GAME_UNKOWNERMANAGER_800C9B84_H
#define GAME_UNKOWNERMANAGER_800C9B84_H

#include "Game/Gadget.h"
#include <dolphin/types.h>
#include "layout_check.h"

class UnkObject_800CB08C;

/* The object that fn_800C9B84 returns: a function-local static that fn_800C9B84 constructs on
 * its first call and caches in s_instance (placeholder name after that function; the original
 * class is unknown). fn_800CB508, fn_800CB534 and fn_800CB560 pass their calls on to field_0x0
 * when it is set. The constructor and destructor are at 0x800CBA08 and 0x800CB9A0 in USA
 * (GUPE8P). */
class UnkOwnerManager_800C9B84 {
  public:
    /* 0x0 */ UnkObject_800CB08C *field_0x0;
    /* 0x4 */ u8 field_0x4;

  private:
    /* Only fn_800C9B84 constructs the manager, once, as its function-local static. Allocates
     * field_0x0 (0x42C bytes, constructed by 0x800CB08C) and sets field_0x4 to 1. */
    UnkOwnerManager_800C9B84();
    friend UnkOwnerManager_800C9B84 *fn_800C9B84();
    /* Deletes field_0x0 and clears it when it is set, then clears field_0x4. Private like the
     * constructor: fn_800C9B84 registers its static for destruction at exit and keeps returning
     * the cached address in s_instance, which the destructor leaves set, so destroying it anywhere
     * else would leave s_instance pointing at a destroyed object. */
    ~UnkOwnerManager_800C9B84();

    /* The object that fn_800C9B84 returns, set on its first call (name inferred). */
    static UnkOwnerManager_800C9B84 *s_instance;

    /* Safeguards: the destructor deletes field_0x0, so a memberwise copy would share it and both
     * copies would delete it. */
    UnkOwnerManager_800C9B84(const UnkOwnerManager_800C9B84 &);
    UnkOwnerManager_800C9B84 &operator=(const UnkOwnerManager_800C9B84 &);
};
CHECK_SIZEOF(UnkOwnerManager_800C9B84, 0x8);

extern "C" {
/* Pass the call on to fn_800CA048 or fn_800CA070 on manager->field_0x0 when it is set, then call
 * fn_800C96A4 or fn_800C96CC (behaviour from their bodies; names unknown). The event manager calls
 * fn_800CB4D8 when it starts and fn_800CB4A8 when it ends. */
void fn_800CB4A8(UnkOwnerManager_800C9B84 *manager);
void fn_800CB4D8(UnkOwnerManager_800C9B84 *manager);
}

#endif
