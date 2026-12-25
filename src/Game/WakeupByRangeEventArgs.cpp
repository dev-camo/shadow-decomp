/* SetControl::WakeupByRangeEventArgs (class name from RTTI): owner-adapter range wakeup helpers.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/WakeupByRangeEventArgs.h"
#include "Game/Gadget.h"
#include "Game/UnkOwnerManager_800C9B84.h"

extern "C" {

/* Wakes the owner up: sets FLAG_WAKE_UP unless its record is active, clears FLAG_ASLEEP and returns
 * owner (unchecked non-null owner). */
SetAdapter *fn_801ED720(SetAdapter *owner, SetAdapterEventArgs *) {
    u32 flags = 0;
    owner->GetFlags(&flags);
    if ((flags & SetAdapter::FLAG_ACTIVE) == 0) {
        owner->SetFlags(SetAdapter::FLAG_WAKE_UP);
    }
    owner->ClearFlags(SetAdapter::FLAG_ASLEEP);
    return owner;
}

/* Computes the horizontal squared distance from owner's position to args->field_0x8; rejects and
 * returns owner early when the squared distance is strictly greater than args->field_0x14 (so
 * equality and unordered comparisons continue to the owner checks) or when owner->IsOutOfRange() is
 * true. Otherwise, unless the owner has a task, sets FLAG_WAKE_UP when its record is not active and
 * clears FLAG_ASLEEP (unchecked non-null owner and baseArgs, where baseArgs must point to a
 * SetControl::WakeupByRangeEventArgs). */
SetAdapter *fn_801ED660(SetAdapter *owner, SetAdapterEventArgs *baseArgs) {
    SetControl::WakeupByRangeEventArgs *args =
        static_cast<SetControl::WakeupByRangeEventArgs *>(baseArgs);
    u32 flags = 0;
    Vector3 pos;
    owner->GetPosition(&pos);
    pos -= args->field_0x8;
    pos.y = 0.0f;
    if (pos.LengthSquared() > args->field_0x14 || owner->IsOutOfRange()) {
        return owner;
    }
    owner->GetFlags(&flags);
    if ((flags & SetAdapter::FLAG_HAS_TASK) != 0) {
        return owner;
    }
    if ((flags & SetAdapter::FLAG_ACTIVE) == 0) {
        owner->SetFlags(SetAdapter::FLAG_WAKE_UP);
    }
    owner->ClearFlags(SetAdapter::FLAG_ASLEEP);
    return owner;
}

/* Puts the owner to sleep: sets FLAG_FINISH when it has a task, sets FLAG_ASLEEP and returns owner
 * (unchecked non-null owner). */
SetAdapter *fn_801ED600(SetAdapter *owner, SetAdapterEventArgs *) {
    u32 flags = 0;
    owner->GetFlags(&flags);
    if ((flags & SetAdapter::FLAG_HAS_TASK) != 0) {
        owner->SetFlags(SetAdapter::FLAG_FINISH);
    }
    owner->SetFlags(SetAdapter::FLAG_ASLEEP);
    return owner;
}

void fn_801ED5A8(int arg0) {
    SetAdapterEventArgs args;
    args.field_0x0 = static_cast<u8>(arg0);
    fn_800CB47C(UnkOwnerManager_800C9B84::Instance(), fn_801ED720, &args);
}

void fn_801ED4B0(int arg0, const Vector3 &center, float rangeSq) {
    SetControl::WakeupByRangeEventArgs args;
    args.field_0x0 = static_cast<u8>(arg0);
    args.field_0x8 = center;
    args.field_0x14 = rangeSq;
    fn_800CB47C(UnkOwnerManager_800C9B84::Instance(), fn_801ED660, &args);
}

void fn_801ED410(int arg0) {
    SetAdapterEventArgs args;
    args.field_0x0 = static_cast<u8>(arg0);
    fn_800CB47C(UnkOwnerManager_800C9B84::Instance(), fn_801ED600, &args);
}

} // extern "C"
