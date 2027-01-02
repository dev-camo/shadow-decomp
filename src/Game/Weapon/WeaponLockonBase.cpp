/* Weapon::WeaponLockonBase and Weapon::LockonTarget (class names from RTTI; file name inferred from
 * the primary class). Helper class and method names without RTTI (LockonBaseImpl, LockonTargetList,
 * LockonSearchArgs and their members) are inferred placeholders. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */

#include "Game/Weapon/WeaponLockonBase.h"

#include "Game/Debug/DebugDisp.h"
#include "Game/Common/LockonTarget.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Common/TargetManageTask.h"
#include "Game/System/BitSet.h"
#include "Game/Weapon/WeaponLockonMark.h"
#include "Game/System/Callback.h"
#include "layout_check.h"

#include <vector>

using Sonicteam::System::Geometry::Line;

namespace Weapon {

/* List of currently locked-on targets owned by LockonBaseImpl (name inferred; no RTTI). */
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
    void UpdateMarks(const Vector3 &referencePos);
    void UnkDeadStripped_8006072C();
    /* Stores the weapon that owns the list. Matching workaround: an inferred inline member (name
     * inferred), of which no copy is known. LockonBaseImpl::SetOwner, four instructions long, stays
     * a call in WeaponLockonBase's constructor (USA (GUPE8P) 0x8005FC48), which the compiler does
     * only to a function that contains a call that could be expanded as well. The North American
     * Xbox release has both expanded there (0x268F0C). Revisit when a release with a
     * copy turns up. */
    void SetOwner(WeaponLockonBase *owner) {
        m_owner = owner;
    }

    /* 0x00 */ std::vector<boost::shared_ptr<LockonTarget> > m_targets;
    /* 0x0C */ WeaponLockonBase *m_owner;
};
CHECK_SIZEOF(Weapon::LockonTargetList, 0x10);

/* Argument bundle passed to LockonBaseImpl's optional custom search callback (name inferred). */
struct LockonSearchArgs {
    LockonSearchArgs(WeaponLockonBase *owner, LockonTargetList *targets, Line *ray, float range)
        : m_owner(owner), m_targets(targets), m_ray(ray), m_range(range) {}

    /* 0x00 */ WeaponLockonBase *m_owner;
    /* 0x04 */ LockonTargetList *m_targets;
    /* 0x08 */ Line *m_ray;
    /* 0x0C */ float m_range;
};
CHECK_SIZEOF(Weapon::LockonSearchArgs, 0x10);

/* Private implementation owned by WeaponLockonBase::m_impl (name inferred; no RTTI). */
class LockonBaseImpl {
  public:
    /* The bit numbers of m_flags. */
    enum Flag {
        FLAG_ENABLED = 0,    /* the weapon may search for targets */
        FLAG_LOCKING_ON = 1, /* it searches: FLAG_ENABLED without FLAG_FIRING */
        FLAG_FIRING = 2      /* it shoots at the targets */
    };

    LockonBaseImpl(int maxTargets);
    ~LockonBaseImpl();

    void SetOwner(WeaponLockonBase *owner);
    void Update(float dt);
    void TickLockon(float dt);
    void Reset();
    int GetTargetCount();
    void SetSearchRay(Matrix34 *matrix, float range);
    void SetDebugColor(const ColorARGB &color);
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
        m_flags.Reset(FLAG_ENABLED);
    }
    void Enable() {
        m_flags.Set(FLAG_ENABLED);
    }
    float StartFire() {
        m_flags.Set(FLAG_FIRING);
        return 0.25f;
    }

    /* 0x00 */ WeaponLockonBase *m_owner;
    /* 0x04 */ BitSet32 m_flags;
    /* 0x08 */ Line m_ray;
    /* 0x20 */ float m_range;
    /* 0x24 */ ColorARGB m_debugColor;
    /* 0x28 */ LockonTargetList m_targets;
    /* 0x38 */ CallbackHolder<bool, LockonSearchArgs &> m_searchCallback;
    /* 0x44 */ int m_maxTargets;
    /* 0x48 */ int m_firedCount;
    /* 0x4C */ int m_shotIndex;
    /* 0x50 */ float m_shotCooldown;
    /* 0x54 */ float m_lockonCooldown;
};
CHECK_SIZEOF_GC(Weapon::LockonBaseImpl, 0x58);
CHECK_SIZEOF_PS2(Weapon::LockonBaseImpl, 0x70);

/* --- Weapon::LockonTarget --- */

LockonTarget::LockonTarget() : m_target(), m_mark(0) {}

LockonTarget::~LockonTarget() {
    ResetTarget();
    DestroyMark();
}

bool LockonTarget::IsValid() {
    return Target::IsEnabled(m_target);
}

void LockonTarget::UpdateMarkReference(const Vector3 &referencePos) {
    if (m_mark) {
        if (!m_mark->IsAlive()) {
            m_mark = 0;
        } else {
            m_mark->SetReferencePosition(referencePos);
        }
    }
}

void LockonTarget::SetTarget(const boost::weak_ptr<Target> &target) {
    m_target = target;
}

const boost::weak_ptr<Target> &LockonTarget::GetTarget() const {
    return m_target;
}

void LockonTarget::ResetTarget() {
    m_target.reset();
}

void LockonTarget::CreateMark() {
    new LockonMark(&m_mark, m_target);
}

void LockonTarget::DestroyMark() {
    if (m_mark) {
        m_mark->DetachOwner();
        m_mark->Finish();
        m_mark = 0;
    }
}

void LockonTarget::AnnounceAttack(const boost::weak_ptr<CharInfo> &attacker) {
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> info = m_target.lock()->GetInfo().lock();
        if (info) {
            info->ReceiveCommand(
                new AnnounceAttackCommand(attacker, AnnounceAttackCommand::KIND_HOMING_BULLET, 4));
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
    if (m_owner) {
        m_owner->OnLockon();
    }
    /* Matching workaround: copy-initialisation reproduces the temporary shared_ptr copy and
     * destroy at USA (GUPE8P) 0x800609D8..0x800609F4; direct-initialisation omits it. */
    boost::shared_ptr<LockonTarget> entry = boost::shared_ptr<LockonTarget>(new LockonTarget());
    entry->SetTarget(target);
    entry->CreateMark();
    m_targets.push_back(entry);
}

void LockonTargetList::ExcludeFrom(boost::shared_ptr<TargetSearchList> list) {
    for (std::vector<boost::shared_ptr<LockonTarget> >::iterator it = m_targets.begin();
         it != m_targets.end(); it++) {
        list->ExcludeTarget((*it)->m_target);
    }
}

void LockonTargetList::PruneExpired() {
    std::vector<boost::shared_ptr<LockonTarget> >::iterator it = m_targets.begin();
    while (it != m_targets.end()) {
        boost::shared_ptr<Target> target = (*it)->m_target.lock();
        if (!target || !target->IsEnabled()) {
            it = m_targets.erase(it);
        } else {
            it++;
        }
    }
}

void LockonTargetList::Clear() {
    m_targets.clear();
}

int LockonTargetList::Count() {
    return m_targets.size();
}

void LockonTargetList::UpdateMarks(const Vector3 &referencePos) {
    for (std::vector<boost::shared_ptr<LockonTarget> >::iterator it = m_targets.begin();
         it != m_targets.end(); it++) {
        (*it)->UpdateMarkReference(referencePos);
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
    m_debugColor = ColorARGB(0xC8, 0xFF, 0, 0);
}

LockonBaseImpl::~LockonBaseImpl() {}

void LockonBaseImpl::SetOwner(WeaponLockonBase *owner) {
    m_owner = owner;
    m_targets.SetOwner(m_owner);
}

void LockonBaseImpl::Update(float dt) {
    m_firedCount = 0;
    m_targets.PruneExpired();
}

void LockonBaseImpl::TickLockon(float dt) {
    if (m_lockonCooldown >= 0.0f) {
        m_lockonCooldown -= dt;
    }

    if (m_flags.Test(FLAG_ENABLED) && !m_flags.Test(FLAG_FIRING)) {
        m_flags.Set(FLAG_LOCKING_ON);
    } else {
        m_flags.Reset(FLAG_LOCKING_ON);
    }

    if (m_flags.Test(FLAG_LOCKING_ON)) {
        if (m_debugColor.alpha > 0) {
            DrawDebugLine(m_ray, m_debugColor);
        }
        if (GetTargetCount() < m_maxTargets && m_lockonCooldown <= 0.0f) {
            if (m_searchCallback) {
                LockonSearchArgs args(m_owner, &m_targets, &m_ray, m_range);
                if (m_searchCallback(args)) {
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
        if (m_flags.Test(FLAG_FIRING) && m_shotIndex == 0 && m_shotCooldown <= 0.0f) {
            m_shotCooldown = m_owner->OnFire(boost::shared_ptr<LockonTarget>(), m_shotIndex);
        } else {
            m_flags.Reset(FLAG_FIRING);
            m_shotIndex = 0;
            m_shotCooldown = 0.0f;
            m_lockonCooldown = 0.0f;
        }
    } else if (m_flags.Test(FLAG_FIRING)) {
        while (m_shotCooldown <= 0.0f && m_shotIndex < GetTargetCount()) {
            boost::shared_ptr<LockonTarget> target = m_targets.Get(m_shotIndex);
            m_shotCooldown = m_owner->OnFire(target, m_shotIndex);
        }
    }

    if (m_shotIndex >= GetTargetCount()) {
        m_flags.Reset(FLAG_FIRING);
        m_targets.Clear();
    }

    Vector3 ownerPos;
    m_owner->GetTransform(&ownerPos, 0);
    m_targets.UpdateMarks(ownerPos);
}

void LockonBaseImpl::Reset() {
    m_flags.Reset(FLAG_ENABLED);
    m_targets.Clear();
}

int LockonBaseImpl::GetTargetCount() {
    return m_targets.Count();
}

void LockonBaseImpl::SetSearchRay(Matrix34 *matrix, float range) {
    m_ray.start = GetTranslation(matrix);
    m_ray.end = *matrix * Vector3(0.0f, 0.0f, range);
    m_range = range;
}

void LockonBaseImpl::SetDebugColor(const ColorARGB &color) {
    m_debugColor = color;
}

void LockonBaseImpl::DefaultSearch() {
    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(TargetManager::Instance()->CreateSearchList());
    Vector3 dir = (m_ray.end - m_ray.start).Normalized();
    searchList->KeepFlags(Target::Status::Weapon | Target::Status::Lockon);
    /* cos(20 degrees): keep targets within a 20-degree cone about the search ray. */
    searchList->KeepInCone(m_ray.start, dir, 0.93969f);
    searchList->KeepInRange(m_ray.start, m_range);
    m_targets.ExcludeFrom(searchList);
    boost::weak_ptr<Target> nearest = searchList->FindNearest(m_ray.start);
    boost::shared_ptr<Target> locked = nearest.lock();
    if (locked) {
        m_targets.Add(nearest);
        m_lockonCooldown = 0.1f;
    }
}

/* --- Weapon::WeaponLockonBase --- */

WeaponLockonBase::WeaponLockonBase(const boost::weak_ptr<CharInfo> &owner, int maxTargets,
                                   Kind::Id kind)
    : WeaponBase(owner, kind, Type::Lockon), m_impl(new LockonBaseImpl(maxTargets)) {
    m_impl->SetOwner(this);
}

WeaponLockonBase::~WeaponLockonBase() {}

void WeaponLockonBase::UpdateLockon(float dt) {
    m_impl->Update(dt);
}

void WeaponLockonBase::TickLockon(float dt) {
    m_impl->TickLockon(dt);
}

float WeaponLockonBase::StartFire() {
    return m_impl->StartFire();
}

void WeaponLockonBase::EnableLockon() {
    m_impl->Enable();
}

void WeaponLockonBase::DisableLockon() {
    m_impl->Disable();
}

void WeaponLockonBase::ResetLockon() {
    m_impl->Reset();
}

int WeaponLockonBase::GetMaxTargets() {
    return m_impl->GetMaxTargets();
}

int WeaponLockonBase::GetTargetCount() {
    return m_impl->GetTargetCount();
}

int WeaponLockonBase::GetFiredCount() {
    return m_impl->GetFiredCount();
}

/* Matching workaround: stands in for a function that the linker removed (name unknown). The copies
 * of function1's destructor and clear stand here (USA (GUPE8P) 0x8005F8F4 and 0x8005F93C), behind a
 * function that calls neither. No kept code gives m_searchCallback a function, so a setter that
 * nothing calls is inferred. Revisit if a build that keeps the function is found. */
void UnkDeadStripped_8005F8F4(WeaponLockonBase *weapon,
                              const CallbackHolder<bool, LockonSearchArgs &>::Function &callback) {
    weapon->m_impl->m_searchCallback = callback;
}

bool WeaponLockonBase::IsLockingOn() {
    return m_impl->m_flags.Test(LockonBaseImpl::FLAG_LOCKING_ON);
}

void WeaponLockonBase::AddFiredCount(int count) {
    m_impl->AddFiredCount(count);
}

void WeaponLockonBase::SetSearchRay(Matrix34 *matrix, float range) {
    m_impl->SetSearchRay(matrix, range);
}

void WeaponLockonBase::SetDebugColor(const ColorARGB &color) {
    m_impl->SetDebugColor(color);
}

} // namespace Weapon
