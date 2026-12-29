/* TargetManageTask, TargetList and TargetSearchList (class names from RTTI) and the target manager
 * that fn_80060058 returns, with the std::list, std::vector and boost::bind copies they use. The
 * file name is inferred from the task class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). The predicates below are the functions that the
 * TargetSearchList filters bind; std::remove_if removes the entries for which they return true.
 * Their names are inferred from what they do. */
#include "Game/TargetManageTask.h"
#include "Game/DebugDisp.h"
#include "Game/CharaColliManager.h"
#include "boost/bind.hpp"
#include <algorithm>

using Sonicteam::System::Geometry::Sphere;

typedef const boost::weak_ptr<Target> *TargetEntry;

/* Stores the squared distance from position to the target's point (its first virtual function,
 * see Target) in field_0x4. */
static void StoreDistance(TargetEntry entry, const Vector3 &position) {
    entry->lock()->field_0x4 = (entry->lock()->fn_801E73EC(&position) - position).LengthSquared();
}

static bool IsInactive(TargetEntry entry) {
    return !entry->lock()->TestFlags(1);
}

static bool IsOutOfRange(TargetEntry entry, float rangeSquared) {
    return entry->lock()->field_0x4 > rangeSquared;
}

/* Targets with bit 1 clear pass from any direction. Otherwise, compare the direction from
 * the target's point to the search position with the target's facing vector. */
static bool IsNotFacing(TargetEntry entry, const Vector3 &position) {
    boost::shared_ptr<Target> target = entry->lock();
    if (!target->TestFlags(2)) {
        return false;
    }
    Vector3 direction = (position - target->fn_801E73EC(&position)).Normalized();
    float dot = Dot(direction, target->m_direction);
    return dot < target->GetFacingLimit();
}

static bool HasFlags(TargetEntry entry, u32 mask) {
    return entry->lock()->TestFlags(mask);
}

static bool HasNoFlags(TargetEntry entry, u32 mask) {
    return !entry->lock()->TestFlags(mask);
}

/* True when the target's character info has expired or is of another category. */
static bool IsOtherCategory(TargetEntry entry, CharInfo::Category category) {
    boost::shared_ptr<Target> target = entry->lock();
    boost::shared_ptr<CharInfo> info = target->m_info.lock();
    if (info) {
        return info->GetCategory() != category;
    }
    return true;
}

/* True unless the dot product of direction with the normalised direction from position to the
 * target's point is greater than limit. */
static bool IsOutsideCone(TargetEntry entry, const Vector3 &position, const Vector3 &direction,
                          float limit) {
    Vector3 offset = entry->lock()->fn_801E73EC(&position) - position;
    return !(Dot(direction, offset.Normalized()) > limit);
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

/* Matching workaround: stands in for a function that the linker removed. The vector's const begin()
 * and the two functions behind it (USA (GUPE8P) 0x801E861C-0x801E8664) stand behind FindNearest,
 * which does not call them, and ahead of their only remaining caller, the copy of Begin()
 * (0x801E8878) behind the copy constructor. The compiler puts an inline function's copy behind the
 * first function that calls it, and it generates a file's last function first, so there was a
 * function here that called the const begin(). The PS2 release (SLUS-21261) has the same copies at
 * the same place (0x2D3CB0-0x2D3CE0). What else the function did is not known. Revisit if a build
 * that keeps it turns up. */
TargetSearchList::Entries::const_iterator UnkDeadStripped_801E861C(const TargetSearchList &list) {
    return list.m_entries.begin();
}

boost::weak_ptr<Target> TargetSearchList::FindNearest(const Vector3 &position) {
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
        nearestDistance = (target->fn_801E73EC(&position) - position).LengthSquared();
    }

    for (++it; it != m_end; ++it) {
        target = (*it)->lock();
        if (target) {
            float distance = (target->fn_801E73EC(&position) - position).LengthSquared();
            if (nearestDistance > distance) {
                nearestDistance = distance;
                nearest = *it;
            }
        }
    }
    return *nearest;
}

void TargetSearchList::KeepInRange(const Vector3 &position, float range) {
    std::for_each(m_entries.begin(), m_end, boost::bind(StoreDistance, _1, position));
    m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(IsOutOfRange, _1, range * range));
}

void TargetSearchList::KeepFacing(const Vector3 &position) {
    m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(IsNotFacing, _1, position));
}

void TargetSearchList::ExcludeFlags(u32 mask) {
    m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(HasFlags, _1, mask));
}

void TargetSearchList::KeepFlags(u32 mask) {
    m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(HasNoFlags, _1, mask));
}

void TargetSearchList::KeepCategory(CharInfo::Category category) {
    m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(IsOtherCategory, _1, category));
}

void TargetSearchList::KeepInCone(const Vector3 &position, const Vector3 &direction, float limit) {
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

int UnkTargetManager_80060058::GetTargetCount() const {
    return static_cast<int>(m_list.m_targets.size());
}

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
    Sphere sphere;
    ColorARGB color(0x80, 0xFF, 0xFF, 0xFF);
    sphere.center = fn_801E7410(target.lock().get());
    sphere.radius = 11.0f;
    DrawDebugSphere(sphere, color);
}

void TargetManageTask::Update(float dt) {
    UnkTargetManager_80060058 *manager = UnkTargetManager_80060058::Instance();
    if (manager->m_debugDraw) {
        std::for_each(manager->m_list.m_targets.begin(), manager->m_list.m_targets.end(),
                      DrawTarget);
    }
}

extern "C" TargetManageTask *fn_801E769C(Task *parent) {
    return new TargetManageTask(parent);
}
