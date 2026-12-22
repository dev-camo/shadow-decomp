/* SetControl::WakeupByRangeEventArgs (class name from RTTI): owner-adapter range wakeup helpers.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/WakeupByRangeEventArgs.h"
#include "Game/Gadget.h"
#include "Game/UnkOwnerManager_800C9B84.h"

extern "C" {

/* If bit 0 of the owner's flags is clear, sets bit 0x800000; clears bit 0x20000 and returns owner
 * (unchecked non-null owner). */
UnkGadgetOwner_800C9CD0 *fn_801ED720(UnkGadgetOwner_800C9CD0 *owner, SetAdapterEventArgs *) {
    u32 flags = 0;
    fn_800C9EC4(owner, &flags);
    if ((flags & 1) == 0) {
        fn_800C9EB0(owner, 0x800000);
    }
    fn_800C9E9C(owner, 0x20000);
    return owner;
}

/* Computes the horizontal squared distance from owner's position to args->field_0x8; rejects and
 * returns owner early when the squared distance is strictly greater than args->field_0x14 (so
 * equality and unordered comparisons continue to the owner checks) or when fn_800C996C(owner) is
 * true. Otherwise, if flag bit 1 is clear, sets bit 0x800000 (when bit 0 is clear) and clears
 * bit 0x20000 (unchecked non-null owner and baseArgs, where baseArgs must point to a
 * SetControl::WakeupByRangeEventArgs). */
UnkGadgetOwner_800C9CD0 *fn_801ED660(UnkGadgetOwner_800C9CD0 *owner,
                                     SetAdapterEventArgs *baseArgs) {
    SetControl::WakeupByRangeEventArgs *args =
        static_cast<SetControl::WakeupByRangeEventArgs *>(baseArgs);
    u32 flags = 0;
    Fn8040Vector3 pos;
    fn_800C9F14(owner, &pos);
    fn_8040CE04(&pos, &args->field_0x8);
    pos.y = 0.0f;
    if (fn_8040CF2C(pos) > args->field_0x14 || fn_800C996C(owner)) {
        return owner;
    }
    fn_800C9EC4(owner, &flags);
    if ((flags & 2) != 0) {
        return owner;
    }
    if ((flags & 1) == 0) {
        fn_800C9EB0(owner, 0x800000);
    }
    fn_800C9E9C(owner, 0x20000);
    return owner;
}

/* If bit 1 of the owner's flags is set, sets bit 4; sets bit 0x20000 and returns owner (unchecked
 * non-null owner). */
UnkGadgetOwner_800C9CD0 *fn_801ED600(UnkGadgetOwner_800C9CD0 *owner, SetAdapterEventArgs *) {
    u32 flags = 0;
    fn_800C9EC4(owner, &flags);
    if ((flags & 2) != 0) {
        fn_800C9EB0(owner, 4);
    }
    fn_800C9EB0(owner, 0x20000);
    return owner;
}

void fn_801ED5A8(int arg0) {
    SetAdapterEventArgs args;
    args.field_0x0 = static_cast<u8>(arg0);
    fn_800CB47C(UnkOwnerManager_800C9B84::Instance(), fn_801ED720, &args);
}

void fn_801ED4B0(int arg0, const Fn8040Vector3 &center, float rangeSq) {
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
