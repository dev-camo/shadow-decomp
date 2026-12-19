/* TargetManageTask, TargetList and TargetSearchList (class names from RTTI) and the target manager
 * that fn_80060058 returns, with the std::list, std::vector and boost::bind copies they use. The
 * file name is inferred from the task class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). The predicates below are the functions that the
 * TargetSearchList filters bind; std::remove_if removes the entries for which they return true.
 * Their names are inferred from what they do.
 *
 * NonMatching (USA 0x801E769C-0x801EB194): 180 of the original's 197 functions have an identical
 * body in the build (relocation targets aside) in USA, Japan and PAL. The rest:
 * - vector::assign (TargetSearchList's copy constructor): the original's chain takes iterators of
 *   two words and converts each element on reading (0x801E87C0-0x801E8824, 0x801E9EE8-0x801EA140,
 *   ten functions); the <vector> assign here takes plain pointers.
 * - The predicate at 0x801E9014 (IsNotFacing): the original keeps the dot product and field_0x24
 *   in registers across the shared pointer's destructor and compares afterwards.
 * - Six of the eight std::remove_if copies: three (0x801E9270, 0x801E9554 and 0x801E96B0) keep
 *   find_if's result in another register; two (0x801E9A18 and 0x801E9C40, 0x88 bytes against the
 *   build's 0x74) destroy their copy of the bind object under a flag that is set only when find_if
 *   found an entry; the copy for CreateSearchList's function pointer (0x801E9E68, 0x80 bytes
 *   against the build's 0x7C) expands find_if in place, leaving only the tail (the
 *   original moves remove_copy_if's result through r31 and branches its nothing-found path there).
 * The build has 45 more functions than the original (242 against 197), among them weak
 * boost::shared_ptr/weak_ptr helpers, boost::bad_weak_ptr and std::exception members and the
 * void-pointer vector's accessors, with their data: raw .text 0x43CC against 0x3AF8, .rodata 0xCD
 * against 0x80, .data 0x78 against 0x38, .sdata 0x38 against 0x20. .sbss holds the nine
 * placeholders and nine compiler temporaries (0x45 bytes) against the original's _1 and twelve
 * temporaries (0x38). .sdata2 has the original's 16 bytes but is writable, where the original's
 * section is read-only. */
#include "Game/TargetManageTask.h"
#include "Game/DebugDisp.h"
#include "Game/UnkWorld_80021B08.h"
#include "boost/bind.hpp"
#include <algorithm>

typedef const boost::weak_ptr<Target> *TargetEntry;

/* Stores the squared distance from position to the target's point (its first virtual function,
 * see Target) in field_0x4. */
static void StoreDistance(TargetEntry entry, const Fn8040Vector3 &position) {
    entry->lock()->field_0x4 = fn_8040CF2C(entry->lock()->fn_801E73EC(&position) - position);
}

static bool IsInactive(TargetEntry entry) {
    return !entry->lock()->TestFlags(1);
}

static bool IsOutOfRange(TargetEntry entry, float rangeSquared) {
    return entry->lock()->field_0x4 > rangeSquared;
}

/* False for a target without bit 1 of m_flags; otherwise true when the dot product of the
 * normalised direction from the target's point to position with the target's field_0x14 is less
 * than its field_0x24. */
static bool IsNotFacing(TargetEntry entry, const Fn8040Vector3 &position) {
    boost::shared_ptr<Target> target = entry->lock();
    if (!target->TestFlags(2)) {
        return false;
    }
    Fn8040Vector3 direction = fn_8040CEE8(position - target->fn_801E73EC(&position));
    float dot = fn_8040CF90(direction, target->field_0x14);
    return dot < target->field_0x24;
}

static bool HasFlags(TargetEntry entry, u32 mask) {
    return entry->lock()->TestFlags(mask);
}

static bool HasNoFlags(TargetEntry entry, u32 mask) {
    return !entry->lock()->TestFlags(mask);
}

/* True when the target's character info has expired or its word at 0x5C differs from value. */
static bool IsOtherField0x5C(TargetEntry entry, s32 value) {
    boost::shared_ptr<Target> target = entry->lock();
    boost::shared_ptr<CharInfo> info = target->m_info.lock();
    if (info) {
        return info->GetField0x5C() != value;
    }
    return true;
}

/* True unless the dot product of direction with the normalised direction from position to the
 * target's point is greater than limit. */
static bool IsOutsideCone(TargetEntry entry, const Fn8040Vector3 &position,
                          const Fn8040Vector3 &direction, float limit) {
    Fn8040Vector3 offset = entry->lock()->fn_801E73EC(&position) - position;
    return !(fn_8040CF90(direction, fn_8040CEE8(offset)) > limit);
}

static bool IsSameTarget(TargetEntry entry, const boost::weak_ptr<Target> &target) {
    return entry->lock() == target.lock();
}

static bool IsCharacter(TargetEntry entry, const boost::shared_ptr<CharInfo> &info) {
    boost::shared_ptr<Target> target = entry->lock();
    boost::shared_ptr<CharInfo> owner = target->m_info.lock();
    if (owner && owner == info) {
        return true;
    }
    return false;
}

TargetList::TargetList() {}

TargetList::~TargetList() {}

TargetSearchList::TargetSearchList(const TargetList &list) {
    m_entries.reserve(list.m_targets.size());
    for (std::list<boost::weak_ptr<Target> >::const_iterator it = list.m_targets.begin();
         it != list.m_targets.end(); it++) {
        m_entries.push_back(&*it);
    }
    m_end = m_entries.end();
}

TargetSearchList::TargetSearchList(const TargetSearchList &other) {
    m_entries.assign(other.Begin(), Entries::const_iterator(other.m_end));
    m_end = m_entries.end();
}

TargetSearchList::~TargetSearchList() {}

boost::weak_ptr<Target> TargetSearchList::FindNearest(const Fn8040Vector3 &position) {
    boost::shared_ptr<Target> target;
    if (m_entries.begin() == m_end) {
        return boost::weak_ptr<Target>();
    }

    Entries::iterator it = m_entries.begin();
    TargetEntry nearest = *it;
    target = nearest->lock();
    float nearestDistance;
    if (!target) {
        nearestDistance = 999999.9f;
    } else {
        nearestDistance = fn_8040CF2C(target->fn_801E73EC(&position) - position);
    }

    for (++it; it != m_end; ++it) {
        target = (*it)->lock();
        if (target) {
            float distance = fn_8040CF2C(target->fn_801E73EC(&position) - position);
            if (nearestDistance > distance) {
                nearestDistance = distance;
                nearest = *it;
            }
        }
    }
    return *nearest;
}

void TargetSearchList::KeepInRange(const Fn8040Vector3 &position, float range) {
    std::for_each(m_entries.begin(), m_end, boost::bind(StoreDistance, _1, position));
    m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(IsOutOfRange, _1, range * range));
}

void TargetSearchList::KeepFacing(const Fn8040Vector3 &position) {
    m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(IsNotFacing, _1, position));
}

void TargetSearchList::ExcludeFlags(u32 mask) {
    m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(HasFlags, _1, mask));
}

void TargetSearchList::KeepFlags(u32 mask) {
    m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(HasNoFlags, _1, mask));
}

void TargetSearchList::KeepField0x5C(s32 value) {
    m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(IsOtherField0x5C, _1, value));
}

void TargetSearchList::KeepInCone(const Fn8040Vector3 &position, const Fn8040Vector3 &direction,
                                  float limit) {
    m_end = std::remove_if(m_entries.begin(), m_end,
                           boost::bind(IsOutsideCone, _1, position, direction, limit));
}

void TargetSearchList::ExcludeTarget(const boost::weak_ptr<Target> &target) {
    m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(IsSameTarget, _1, target));
}

void TargetSearchList::ExcludeCharacter(const boost::weak_ptr<CharInfo> &info) {
    if (!info.expired()) {
        boost::shared_ptr<CharInfo> owner = info.lock();
        m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(IsCharacter, _1, owner));
    }
}

UnkTargetManager_80060058::UnkTargetManager_80060058() : m_debugDraw(false) {}

UnkTargetManager_80060058::~UnkTargetManager_80060058() {}

void fn_801E7AF4(UnkTargetManager_80060058 *manager, boost::shared_ptr<Target> target) {
    if (!(target->m_flags & 0x800000)) {
        target->m_flags |= 0x800000;
        manager->m_list.m_targets.push_back(boost::weak_ptr<Target>(target));
    }
}

void fn_801E7A20(UnkTargetManager_80060058 *manager) {
    typedef std::list<boost::weak_ptr<Target> >::iterator iterator;
    iterator it = manager->m_list.m_targets.begin();
    while (it != manager->m_list.m_targets.end()) {
        iterator current = it++;
        boost::shared_ptr<Target> target = current->lock();
        if (!target) {
            manager->m_list.m_targets.erase(current);
        }
    }
}

TargetSearchList *UnkTargetManager_80060058::CreateSearchList() {
    TargetSearchList *list = new TargetSearchList(m_list);
    list->m_end = std::remove_if(list->m_entries.begin(), list->m_entries.end(), IsInactive);
    return list;
}

TargetManageTask::~TargetManageTask() {}

static void DrawTarget(boost::weak_ptr<Target> target) {
    UnkSphere_80021C04 sphere;
    UnkDebugColor_802E0E84 color(0x80, 0xFF, 0xFF, 0xFF);
    sphere.m_center = fn_801E7410(target.lock().get());
    sphere.m_radius = 11.0f;
    fn_802E0F3C(&sphere, color);
}

void TargetManageTask::Update(float dt) {
    UnkTargetManager_80060058 *manager = UnkTargetManagerSingleton_80060058::Instance();
    if (manager->m_debugDraw) {
        std::for_each(manager->m_list.m_targets.begin(), manager->m_list.m_targets.end(),
                      DrawTarget);
    }
}

extern "C" TargetManageTask *fn_801E769C(Task *parent) {
    return new TargetManageTask(parent);
}
