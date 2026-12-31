/* Puts objects of the set data to sleep and wakes them up. File name inferred from the namespace,
 * which is known from the RTTI name of WakeupByRangeEventArgs. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Common/SetControl.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Set/SetManager.h"

namespace SetControl {

/* The three callbacks visit all adapters that ForEachAdapter selects (they never return null). */

/* The next update activates a record that is not active (FLAG_WAKE_UP). */
SetAdapter *WakeupCallback(SetAdapter *adapter, SetAdapterEventArgs *) {
    u32 flags = 0;
    adapter->GetFlags(&flags);
    if ((flags & SetAdapter::FLAG_ACTIVE) == 0) {
        adapter->SetFlags(SetAdapter::FLAG_WAKE_UP);
    }
    adapter->ClearFlags(SetAdapter::FLAG_ASLEEP);
    return adapter;
}

/* The same for an adapter whose object does not exist yet, within the range of baseArgs (a
 * WakeupByRangeEventArgs) and of the camera. */
SetAdapter *WakeupByRangeCallback(SetAdapter *adapter, SetAdapterEventArgs *baseArgs) {
    WakeupByRangeEventArgs *args = static_cast<WakeupByRangeEventArgs *>(baseArgs);
    u32 flags = 0;
    Vector3 pos;
    adapter->GetPosition(&pos);
    pos -= args->m_center;
    pos.y = 0.0f;
    if (pos.LengthSquared() > args->m_rangeSquared || adapter->IsOutOfRange()) {
        return adapter;
    }
    adapter->GetFlags(&flags);
    if ((flags & SetAdapter::FLAG_HAS_TASK) != 0) {
        return adapter;
    }
    if ((flags & SetAdapter::FLAG_ACTIVE) == 0) {
        adapter->SetFlags(SetAdapter::FLAG_WAKE_UP);
    }
    adapter->ClearFlags(SetAdapter::FLAG_ASLEEP);
    return adapter;
}

/* An object that exists has to remove itself. */
SetAdapter *SleepCallback(SetAdapter *adapter, SetAdapterEventArgs *) {
    u32 flags = 0;
    adapter->GetFlags(&flags);
    if ((flags & SetAdapter::FLAG_HAS_TASK) != 0) {
        adapter->SetFlags(SetAdapter::FLAG_FINISH);
    }
    adapter->SetFlags(SetAdapter::FLAG_ASLEEP);
    return adapter;
}

void Wakeup(int comId) {
    SetAdapterEventArgs args;
    args.m_comId = static_cast<u8>(comId);
    SetManager::Instance()->ForEachAdapter(WakeupCallback, &args);
}

void WakeupByRange(int comId, const Vector3 &center, float rangeSquared) {
    WakeupByRangeEventArgs args;
    args.m_comId = static_cast<u8>(comId);
    args.m_center = center;
    args.m_rangeSquared = rangeSquared;
    SetManager::Instance()->ForEachAdapter(WakeupByRangeCallback, &args);
}

void Sleep(int comId) {
    SetAdapterEventArgs args;
    args.m_comId = static_cast<u8>(comId);
    SetManager::Instance()->ForEachAdapter(SleepCallback, &args);
}

} // namespace SetControl
