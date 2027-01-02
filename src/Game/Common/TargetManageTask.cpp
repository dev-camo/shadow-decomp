/* TargetManageTask, TargetList and TargetSearchList (class names from RTTI) and TargetManager, with
 * the std::list, std::vector and boost::bind copies they use. The file name is inferred from the
 * task class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). The predicates below are the functions that the TargetSearchList filters
 * bind; std::remove_if removes the entries for which they return true. Their names are inferred
 * from what they do. */
#include "Game/Common/TargetManageTask.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Collision/CharaColliManager.h"
#include "boost/bind.hpp"
#include <algorithm>

using Sonicteam::System::Geometry::Sphere;

typedef const boost::weak_ptr<Target> *TargetEntry;

/* Stores the squared distance from position to the target's point (its first virtual function, see
 * Target) in m_distanceSquared. */
static void StoreDistance(TargetEntry entry, const Vector3 &position) {
    entry->lock()->m_distanceSquared =
        (entry->lock()->GetClosestPoint(&position) - position).LengthSquared();
}

static bool IsInactive(TargetEntry entry) {
    return !entry->lock()->IsEnabled();
}

static bool IsOutOfRange(TargetEntry entry, float rangeSquared) {
    return entry->lock()->m_distanceSquared > rangeSquared;
}

/* Targets without Status::Directional pass from any direction. Otherwise, compare the direction
 * from the target's point to the search position with the target's facing vector. */
static bool IsNotFacing(TargetEntry entry, const Vector3 &position) {
    boost::shared_ptr<Target> target = entry->lock();
    if (!target->TestFlags(Target::Status::Directional)) {
        return false;
    }
    Vector3 direction = (position - target->GetClosestPoint(&position)).Normalized();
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
    boost::shared_ptr<CharInfo> info = target->GetInfo().lock();
    if (info) {
        return info->GetCategory() != category;
    }
    return true;
}

/* True unless the dot product of direction with the normalised direction from position to the
 * target's point is greater than limit. */
static bool IsOutsideCone(TargetEntry entry, const Vector3 &position, const Vector3 &direction,
                          float limit) {
    Vector3 offset = entry->lock()->GetClosestPoint(&position) - position;
    if (Dot(direction, offset.Normalized()) > limit) {
        return false;
    }
    return true;
}

static bool IsSameTarget(TargetEntry entry, const boost::weak_ptr<Target> &target) {
    return entry->lock() == target.lock();
}

static bool IsCharacter(TargetEntry entry, const boost::shared_ptr<CharInfo> &info) {
    boost::shared_ptr<Target> target = entry->lock();
    boost::shared_ptr<CharInfo> owner = target->GetInfo().lock();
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
        nearestDistance = (target->GetClosestPoint(&position) - position).LengthSquared();
    }

    for (++it; it != m_end; it++) {
        target = (*it)->lock();
        if (target) {
            float distance = (target->GetClosestPoint(&position) - position).LengthSquared();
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
    if (info.expired()) {
        return;
    }

    boost::shared_ptr<CharInfo> owner = info.lock();
    m_end = std::remove_if(m_entries.begin(), m_end, boost::bind(IsCharacter, _1, owner));
}

TargetManager::TargetManager() : m_debugDraw(false) {}

TargetManager::~TargetManager() {}

int TargetManager::GetTargetCount() const {
    return static_cast<int>(m_list.m_targets.size());
}

void TargetManager::AddTarget(boost::shared_ptr<Target> target) {
    if (target->m_flags & Target::Status::Registered) {
        return;
    }

    target->m_flags |= Target::Status::Registered;
    m_list.m_targets.push_back(boost::weak_ptr<Target>(target));
}

void TargetManager::RemoveExpiredTargets() {
    typedef std::list<boost::weak_ptr<Target> >::iterator iterator;
    iterator it = m_list.m_targets.begin();
    while (it != m_list.m_targets.end()) {
        iterator current = it++;
        boost::shared_ptr<Target> target = current->lock();
        if (!target) {
            m_list.m_targets.erase(current);
        }
    }
}

TargetSearchList *TargetManager::CreateSearchList() {
    TargetSearchList *list = new TargetSearchList(m_list);
    list->m_end = std::remove_if(list->m_entries.begin(), list->m_entries.end(), IsInactive);
    return list;
}

TargetManageTask::TargetManageTask(Task *parent) : Task(parent) {
    m_name = "TargetManager";
}

TargetManageTask::~TargetManageTask() {}

static void DrawTarget(boost::weak_ptr<Target> target) {
    Sphere sphere;
    ColorARGB color(0x80, 0xFF, 0xFF, 0xFF);
    sphere.center = target.lock()->GetPosition();
    sphere.radius = 11.0f;
    DrawDebugSphere(sphere, color);
}

void TargetManageTask::Update(float dt) {
    TargetManager *manager = TargetManager::Instance();
    if (manager->m_debugDraw) {
        std::for_each(manager->m_list.m_targets.begin(), manager->m_list.m_targets.end(),
                      DrawTarget);
    }
}

TargetManageTask *TargetManageTask::Create(Task *parent) {
    return new TargetManageTask(parent);
}
