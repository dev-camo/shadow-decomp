/* Weapon::WeaponLockonBase and Weapon::LockonTarget (class names from RTTI; file name inferred
 * from the primary class). Helper class and method names without RTTI (LockonBaseImpl,
 * LockonTargetList, LockonSearchArgs, UnkLockonCallback and their members) are inferred
 * placeholders. Smart-pointer calls use .get()-> where the original loads the raw pointer in place
 * and -> where the original calls the kept out-of-line operator-> copy. Definitions are in reverse
 * address order for MWCC's -inline deferred emission. */

#include "Game/WeaponLockonBase.h"

#include "Game/DebugDisp.h"
#include "Game/LockonTarget.h"
#include "Game/PlayerCommands.h"
#include "Game/TargetManageTask.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/WeaponLockonMark.h"
#include "boost/function.hpp"
#include "layout_check.h"

#include <vector>

namespace Weapon {

/* List of currently locked-on targets owned by LockonBaseImpl (placeholder name; no RTTI). */
class LockonTargetList {
  public:
    LockonTargetList();
    ~LockonTargetList();

    boost::shared_ptr<LockonTarget> Get(int index);
    void Add(const boost::weak_ptr<Target> &target);
    void ExcludeFrom(boost::shared_ptr<TargetSearchList> list);
    void PruneExpired();
    void Clear();
    int Count();
    void UpdateMarks(const Fn8040Vector3 &offset);
    void UnkDeadStripped_8006072C();

    /* 0x00 */ std::vector<boost::shared_ptr<LockonTarget> > m_targets;
    /* 0x0C */ WeaponLockonBase *m_owner;
};
CHECK_SIZEOF(Weapon::LockonTargetList, 0x10);

/* Argument bundle passed to LockonBaseImpl's optional custom search callback (placeholder name). */
struct LockonSearchArgs {
    LockonSearchArgs(WeaponLockonBase *owner, LockonTargetList *targets, UnkSegment_80020A20 *ray,
                     float range)
        : m_owner(owner), m_targets(targets), m_ray(ray), m_range(range) {}

    /* 0x00 */ WeaponLockonBase *m_owner;
    /* 0x04 */ LockonTargetList *m_targets;
    /* 0x08 */ UnkSegment_80020A20 *m_ray;
    /* 0x0C */ float m_range;
};
CHECK_SIZEOF(Weapon::LockonSearchArgs, 0x10);

/* Thin 12-byte wrapper around boost::function1<bool, LockonSearchArgs &> (placeholder name). */
class UnkLockonCallback {
  public:
    UnkLockonCallback() : m_func() {}
    ~UnkLockonCallback() {}

    bool HasCallback() const {
        return !m_func.empty();
    }

    bool IsBound() const {
        return HasCallback();
    }

    bool Invoke(LockonSearchArgs &args) {
        if (m_func.empty()) {
            return false;
        }
        return m_func(args);
    }

    /* 0x00 */ boost::function1<bool, LockonSearchArgs &> m_func;
};
CHECK_SIZEOF(Weapon::UnkLockonCallback, 0xC);

/* Private implementation owned by WeaponLockonBase::m_impl (placeholder name; no RTTI). */
class LockonBaseImpl {
  public:
    LockonBaseImpl(int maxTargets);
    ~LockonBaseImpl();

    void SetOwner(WeaponLockonBase *owner);
    void Update(float dt);
    void TickLockon(float dt);
    void Reset();
    int GetTargetCount();
    void SetSearchRay(Fn8040Matrix34 *matrix, float range);
    void SetDebugColor(const UnkDebugColor_802E0E84 &color);
    void DefaultSearch();

    void AddFiredCount(int count) {
        m_firedCount += count;
        m_shotIndex++;
    }
    int GetFiredCount() const {
        return m_firedCount;
    }
    int GetMaxTargets() const {
        return m_maxTargets;
    }
    void Disable() {
        m_flags.Reset(0);
    }
    void Enable() {
        m_flags.Set(0);
    }
    float StartFire() {
        m_flags.Set(2);
        return 0.25f;
    }

    /* 0x00 */ WeaponLockonBase *m_owner;
    /* 0x04 */ UnkBitFlagWord<u32> m_flags;
    /* 0x08 */ UnkSegment_80020A20 m_ray;
    /* 0x20 */ float m_range;
    /* 0x24 */ UnkDebugColor_802E0E84 m_debugColor;
    /* 0x28 */ LockonTargetList m_targets;
    /* 0x38 */ UnkLockonCallback m_searchCallback;
    /* 0x44 */ int m_maxTargets;
    /* 0x48 */ int m_firedCount;
    /* 0x4C */ int m_shotIndex;
    /* 0x50 */ float m_shotCooldown;
    /* 0x54 */ float m_lockonCooldown;
};
CHECK_SIZEOF(Weapon::LockonBaseImpl, 0x58);

/* --- Weapon::LockonTarget --- */

LockonTarget::LockonTarget() : field_0x0(), field_0x8(0) {}

/* Matching workaround: #pragma auto_inline on keeps boost::checked_delete<LockonTarget> out of
 * line under -inline noauto so checked_deleter<LockonTarget>::operator() calls it (USA (GUPE8P)
 * 0x80060BB4 -> 0x80060BD8). */
#pragma auto_inline on
LockonTarget::~LockonTarget() {
    fn_80060FB4();
    fn_80060F20();
}
#pragma auto_inline reset

bool LockonTarget::fn_80061110() {
    return fn_801E7094(field_0x0);
}

/* Matching workaround: #pragma auto_inline on lets LockonTargetList::UpdateMarks expand
 * fn_800610B4 in place (keeping shared_ptr<LockonTarget>::operator-> out of line at USA (GUPE8P)
 * 0x80060810) while still emitting the global out-of-line definition at 0x800610B4 for external
 * callers. */
#pragma auto_inline on
void LockonTarget::fn_800610B4(const Fn8040Vector3 &offset) {
    if (field_0x8 != 0) {
        if (!fn_8004EAC0(field_0x8)) {
            field_0x8 = 0;
        } else {
            field_0x8->fn_80061D10(offset);
        }
    }
}
#pragma auto_inline reset

void LockonTarget::fn_80061054(const boost::weak_ptr<Target> &object) {
    field_0x0 = object;
}

const boost::weak_ptr<Target> &LockonTarget::fn_80061050() const {
    return field_0x0;
}

void LockonTarget::fn_80060FB4() {
    field_0x0.reset();
}

/* Matching workaround: #pragma auto_inline on lets LockonTargetList::Add expand fn_80060F70 in
 * place (keeping shared_ptr<LockonTarget>::operator-> out of line at USA (GUPE8P) 0x80060810)
 * while still emitting the global out-of-line definition at 0x80060F70 for external callers. */
#pragma auto_inline on
void LockonTarget::fn_80060F70() {
    new LockonMark(&field_0x8, field_0x0);
}
#pragma auto_inline reset

void LockonTarget::fn_80060F20() {
    if (field_0x8 != 0) {
        field_0x8->fn_80061D04();
        field_0x8->Finish();
        field_0x8 = 0;
    }
}

void LockonTarget::fn_80060E58(const boost::weak_ptr<CharInfo> &attacker) {
    if (!field_0x0.expired()) {
        boost::shared_ptr<CharInfo> info = field_0x0.lock()->m_info.lock();
        if (info.get() != 0) {
            info->fn_801DC980(new AnnounceAttackCommand(attacker, 3, 4));
        }
    }
}

/* --- Weapon::LockonTargetList --- */

LockonTargetList::LockonTargetList() {
    m_targets.reserve(8);
    m_owner = 0;
}

LockonTargetList::~LockonTargetList() {}

boost::shared_ptr<LockonTarget> LockonTargetList::Get(int index) {
    return m_targets[index];
}

void LockonTargetList::Add(const boost::weak_ptr<Target> &target) {
    if (m_owner != 0) {
        m_owner->fn_80276BB4();
    }
    /* Matching workaround: copy-initialisation reproduces the temporary shared_ptr copy and
     * destroy at USA (GUPE8P) 0x800609D8..0x800609F4; direct-initialisation omits it. */
    boost::shared_ptr<LockonTarget> entry = boost::shared_ptr<LockonTarget>(new LockonTarget());
    entry.get()->fn_80061054(target);
    entry->fn_80060F70();
    m_targets.push_back(entry);
}

void LockonTargetList::ExcludeFrom(boost::shared_ptr<TargetSearchList> list) {
    for (std::vector<boost::shared_ptr<LockonTarget> >::iterator it = m_targets.begin();
         it != m_targets.end(); ++it) {
        list.get()->ExcludeTarget((*it).get()->field_0x0);
    }
}

void LockonTargetList::PruneExpired() {
    std::vector<boost::shared_ptr<LockonTarget> >::iterator it = m_targets.begin();
    while (it != m_targets.end()) {
        boost::shared_ptr<Target> target = (*it).get()->field_0x0.lock();
        if (target.get() == 0 || !target->TestFlags(1)) {
            it = m_targets.erase(it);
        } else {
            ++it;
        }
    }
}

void LockonTargetList::Clear() {
    m_targets.clear();
}

int LockonTargetList::Count() {
    return m_targets.size();
}

void LockonTargetList::UpdateMarks(const Fn8040Vector3 &offset) {
    for (std::vector<boost::shared_ptr<LockonTarget> >::iterator it = m_targets.begin();
         it != m_targets.end(); ++it) {
        (*it)->fn_800610B4(offset);
    }
}

/* Matching workaround: dead-stripped in the shipped binary; iterating m_targets here emits
 * std::vector::end() and std::vector::begin() before UpdateMarks (USA (GUPE8P)
 * 0x8006072C..0x80060780). */
void LockonTargetList::UnkDeadStripped_8006072C() {
    for (std::vector<boost::shared_ptr<LockonTarget> >::iterator it = m_targets.begin();
         it != m_targets.end(); ++it) {
    }
}

/* --- Weapon::LockonBaseImpl --- */

/* Matching workaround: the original constructor leaves m_owner, m_range, m_firedCount,
 * m_shotIndex, m_shotCooldown and m_lockonCooldown uninitialised (m_owner is set immediately
 * afterwards by SetOwner; TickLockon reads m_shotCooldown, m_lockonCooldown and m_range).
 * Portable builds (#ifndef SHADOW_MATCHING) zero them. Revisit if an earlier writer is found. */
LockonBaseImpl::LockonBaseImpl(int maxTargets)
    :
#ifndef SHADOW_MATCHING
      m_owner(0),
#endif
      m_flags(), m_ray(),
#ifndef SHADOW_MATCHING
      m_range(0.0f),
#endif
      m_targets(), m_searchCallback(), m_maxTargets(maxTargets)
#ifndef SHADOW_MATCHING
      ,
      m_firedCount(0), m_shotIndex(0), m_shotCooldown(0.0f), m_lockonCooldown(0.0f)
#endif
{
    m_debugColor = UnkDebugColor_802E0E84(0xC8, 0xFF, 0, 0);
}

/* Matching workaround: #pragma auto_inline on emits the out-of-line boost::checked_delete call
 * from boost::scoped_ptr<LockonBaseImpl>::~scoped_ptr under -inline noauto. */
#pragma auto_inline on
LockonBaseImpl::~LockonBaseImpl() {}
#pragma auto_inline reset

void LockonBaseImpl::SetOwner(WeaponLockonBase *owner) {
    m_owner = owner;
    m_targets.m_owner = m_owner;
}

void LockonBaseImpl::Update(float dt) {
    m_firedCount = 0;
    m_targets.PruneExpired();
}

void LockonBaseImpl::TickLockon(float dt) {
    if (m_lockonCooldown >= 0.0f) {
        m_lockonCooldown -= dt;
    }

    if (m_flags.Test(0) && !m_flags.Test(2)) {
        m_flags.Set(1);
    } else {
        m_flags.Reset(1);
    }

    if (m_flags.Test(1)) {
        if (m_debugColor.field_0x0 != 0) {
            fn_802E0B58(m_ray, m_debugColor);
        }
        if (GetTargetCount() < m_maxTargets && m_lockonCooldown <= 0.0f) {
            if (m_searchCallback.IsBound()) {
                LockonSearchArgs args(m_owner, &m_targets, &m_ray, m_range);
                if (m_searchCallback.Invoke(args)) {
                    m_lockonCooldown = 0.1f;
                }
            } else {
                DefaultSearch();
            }
        }
    }

    if (m_shotCooldown > 0.0f) {
        m_shotCooldown -= dt;
        if (m_shotCooldown < 0.0f) {
            m_shotCooldown = 0.0f;
        }
    }

    if (GetTargetCount() <= 0) {
        if (m_flags.Test(2) && m_shotIndex == 0 && m_shotCooldown <= 0.0f) {
            m_shotCooldown = m_owner->fn_80276BE4(boost::shared_ptr<LockonTarget>(), m_shotIndex);
        } else {
            m_flags.Reset(2);
            m_shotIndex = 0;
            m_shotCooldown = 0.0f;
            m_lockonCooldown = 0.0f;
        }
    } else if (m_flags.Test(2)) {
        while (m_shotCooldown <= 0.0f && m_shotIndex < GetTargetCount()) {
            boost::shared_ptr<LockonTarget> target = m_targets.Get(m_shotIndex);
            m_shotCooldown = m_owner->fn_80276BE4(target, m_shotIndex);
        }
    }

    if (m_shotIndex >= GetTargetCount()) {
        m_flags.Reset(2);
        m_targets.Clear();
    }

    Fn8040Vector3 ownerPos;
    m_owner->fn_8005CF90(&ownerPos, 0);
    m_targets.UpdateMarks(ownerPos);
}

void LockonBaseImpl::Reset() {
    m_flags.Reset(0);
    m_targets.Clear();
}

int LockonBaseImpl::GetTargetCount() {
    return m_targets.Count();
}

void LockonBaseImpl::SetSearchRay(Fn8040Matrix34 *matrix, float range) {
    m_ray.start = fn_8040FB08(matrix);
    m_ray.end = fn_8040B67C(*matrix, Fn8040Vector3(0.0f, 0.0f, range));
    m_range = range;
}

void LockonBaseImpl::SetDebugColor(const UnkDebugColor_802E0E84 &color) {
    m_debugColor = color;
}

void LockonBaseImpl::DefaultSearch() {
    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(UnkTargetManagerSingleton_80060058::Instance()->CreateSearchList());
    Fn8040Vector3 dir = fn_8040CEE8(m_ray.end - m_ray.start);
    searchList.get()->KeepFlags(0x1800);
    /* cos(20 degrees): keep targets within a 20-degree cone about the search ray. */
    searchList.get()->KeepInCone(m_ray.start, dir, 0.93969f);
    searchList.get()->KeepInRange(m_ray.start, m_range);
    m_targets.ExcludeFrom(searchList);
    boost::weak_ptr<Target> nearest = searchList.get()->FindNearest(m_ray.start);
    boost::shared_ptr<Target> locked = nearest.lock();
    if (locked.get() != 0) {
        m_targets.Add(nearest);
        m_lockonCooldown = 0.1f;
    }
}

/* --- Weapon::WeaponLockonBase --- */

WeaponLockonBase::WeaponLockonBase(const boost::weak_ptr<CharInfo> &owner, int lockonType,
                                   int weaponType)
    : WeaponBase(owner, weaponType, 3), m_impl(new LockonBaseImpl(lockonType)) {
    m_impl.get()->SetOwner(this);
}

WeaponLockonBase::~WeaponLockonBase() {}

void WeaponLockonBase::fn_8005FAF0(float dt) {
    m_impl.get()->Update(dt);
}

void WeaponLockonBase::fn_8005FACC(float dt) {
    m_impl.get()->TickLockon(dt);
}

float WeaponLockonBase::fn_8005FA98() {
    return m_impl->StartFire();
}

void WeaponLockonBase::fn_8005FA68() {
    m_impl->Enable();
}

void WeaponLockonBase::fn_8005FA38() {
    m_impl->Disable();
}

void WeaponLockonBase::fn_8005FA14() {
    m_impl.get()->Reset();
}

int WeaponLockonBase::fn_8005F9EC() {
    return m_impl->GetMaxTargets();
}

int WeaponLockonBase::fn_8005F9C8() {
    return m_impl.get()->GetTargetCount();
}

int WeaponLockonBase::fn_8005F9A0() {
    return m_impl->GetFiredCount();
}

/* Matching workaround: order-only stand-in (dead-stripped in the shipped binary); its body only
 * reproduces the emission order of boost::function1's kept destructor and clear() copies between
 * fn_8005F8C8 and fn_8005F9A0 (USA (GUPE8P) 0x8005F8F4 and 0x8005F93C). */
void UnkDeadStripped_8005F8F4(const boost::function1<bool, LockonSearchArgs &> &callback) {
    boost::function1<bool, LockonSearchArgs &> copy(callback);
}

bool WeaponLockonBase::fn_8005F8C8() {
    return m_impl->m_flags.Test(1);
}

void WeaponLockonBase::fn_8005F878(int count) {
    m_impl->AddFiredCount(count);
}

void WeaponLockonBase::fn_8005F854(Fn8040Matrix34 *matrix, float range) {
    m_impl.get()->SetSearchRay(matrix, range);
}

void WeaponLockonBase::fn_8005F830(const UnkDebugColor_802E0E84 &color) {
    m_impl.get()->SetDebugColor(color);
}

} // namespace Weapon
