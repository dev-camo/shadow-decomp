#ifndef GAME_UNKOWNERMANAGER_800C9B84_H
#define GAME_UNKOWNERMANAGER_800C9B84_H

#include "Game/Gadget.h"
#include "Game/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

class SetDataControl;

/* The manager of the set data and its adapters, the gadgets' owners (placeholder name after its
 * accessor, USA (GUPE8P) 0x800C9B84; the class has no RTTI). fn_800CB508, fn_800CB534 and
 * fn_800CB560 pass their calls on to field_0x0 when it is set. The constructor and destructor are
 * at 0x800CBA08 and 0x800CB9A0. */
class UnkOwnerManager_800C9B84 : public Sonicteam::System::Singleton<UnkOwnerManager_800C9B84> {
  public:
    /* 0x0 */ SetDataControl *field_0x0;
    /* 0x4 */ u8 field_0x4;

  private:
    /* Only CreateStatic::Create constructs the manager, once, and registers it for destruction at
     * exit. */
    friend class Sonicteam::System::CreateStatic<UnkOwnerManager_800C9B84>;
    /* Allocates field_0x0 (0x42C bytes, constructed by 0x800CB08C) and sets field_0x4 to 1. */
    UnkOwnerManager_800C9B84();
    /* Deletes field_0x0 and clears it when it is set, then clears field_0x4. */
    ~UnkOwnerManager_800C9B84();

    /* Safeguards: the destructor deletes field_0x0, so a memberwise copy would share it and both
     * copies would delete it. */
    UnkOwnerManager_800C9B84(const UnkOwnerManager_800C9B84 &);
    UnkOwnerManager_800C9B84 &operator=(const UnkOwnerManager_800C9B84 &);
};
CHECK_SIZEOF(UnkOwnerManager_800C9B84, 0x8);

extern "C" {
/* Pass the call on to fn_800CA048 or fn_800CA070 on manager->field_0x0 when it is set, then call
 * ResumeSetAdapters or SuspendSetAdapters (behaviour from their bodies; names unknown). The event
 * manager calls fn_800CB4D8 when it starts and fn_800CB4A8 when it ends. */
void fn_800CB4A8(UnkOwnerManager_800C9B84 *manager);
void fn_800CB4D8(UnkOwnerManager_800C9B84 *manager);
}

#endif
