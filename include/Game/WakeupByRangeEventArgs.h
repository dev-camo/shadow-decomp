#ifndef GAME_WAKEUPBYRANGEEVENTARGS_H
#define GAME_WAKEUPBYRANGEEVENTARGS_H

#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

class UnkGadgetOwner_800C9CD0;
class UnkOwnerManager_800C9B84;

/* SetAdapterEventArgs (class name from RTTI): 8-byte base event-argument record passed through
 * fn_800CB47C to owner-adapter callbacks. The vtable pointer sits at 0x4 after field_0x0. */
class SetAdapterEventArgs {
  public:
    /* 0x0 */ u32 field_0x0;

    SetAdapterEventArgs() : field_0x0(0) {}
    virtual ~SetAdapterEventArgs() {}
};
CHECK_SIZEOF(SetAdapterEventArgs, 0x8);

namespace SetControl {

/* SetControl::WakeupByRangeEventArgs (class name from RTTI, with SetAdapterEventArgs as its only
 * base): 0x18-byte event-argument record carrying a reference position at 0x8 and a squared
 * horizontal range threshold at 0x14. */
class WakeupByRangeEventArgs : public SetAdapterEventArgs {
  public:
    WakeupByRangeEventArgs() {}
    virtual ~WakeupByRangeEventArgs() {}

    /* 0x08 */ Fn8040Vector3 field_0x8;
    /* 0x14 */ float field_0x14;
};
CHECK_SIZEOF(WakeupByRangeEventArgs, 0x18);

} // namespace SetControl

typedef UnkGadgetOwner_800C9CD0 *(*UnkSetAdapterCallback_800CB47C)(UnkGadgetOwner_800C9CD0 *owner,
                                                                   SetAdapterEventArgs *args);

extern "C" {
/* Passes manager->field_0x0 (when non-null), callback and args to fn_800C9F68 (behaviour from
 * its body; unchecked non-null manager). */
void fn_800CB47C(UnkOwnerManager_800C9B84 *manager, UnkSetAdapterCallback_800CB47C callback,
                 SetAdapterEventArgs *args);

/* Dispatches fn_801ED600 / fn_801ED660 / fn_801ED720 across the owner manager (behaviour from
 * their bodies). */
void fn_801ED410(u8 arg0);
void fn_801ED4B0(u8 arg0, const Fn8040Vector3 &center, float rangeSq);
void fn_801ED5A8(u8 arg0);
}

#endif
