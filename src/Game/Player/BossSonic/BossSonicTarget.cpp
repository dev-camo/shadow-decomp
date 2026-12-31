/* Player::Npc::BossSonicTarget, the target object of Boss Sonic (file name inferred from the
 * class name in RTTI). It follows Player::Npc::NpcTarget (NpcTarget.cpp) with a different
 * target kind and search mask. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/BossSonic/BossSonic.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Common/Target.h"
#include "Game/Common/TargetManageTask.h"
#include "Game/System/RsFramework.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace Player {
namespace Npc {

/* Pimpl implementation of BossSonicTarget (0x18 bytes; class and member names inferred). */
struct BossSonicTarget::Impl {
    /* Constructs the empty pointers; Init sets the other members. */
    Impl();
    ~Impl();

    /* Keeps parent and npc, and when the parent's own Target can be locked, gives it the player's
     * side and makes it a target of homing attacks and weapons, and assembles m_searchFlags: all
     * sides but the player's, and the places of the NPC's own mission (behaviour from the body).
     * When the lock fails, m_searchFlags stays 0 and Update keeps no target. On the locked path npc
     * must be live. */
    void Init(BossSonicTarget *parent, const boost::shared_ptr<Npc> &npc);
    /* Finds the target nearest to Boss Sonic (behaviour from the body): one filter keeps the
     * targets whose flags share any bit with m_searchFlags, then the targets on the player's side
     * and the parent's own Target are excluded. Keeps the result as a weak pointer, which can
     * expire after the search. */
    void Update();

    /* 0x00 */ BossSonicTarget *m_parent;
    /* 0x04 */ boost::shared_ptr<Npc> m_npc;
    /* 0x0C */ boost::weak_ptr<Target> m_nearestTarget;
    /* 0x14 */ u32 m_searchFlags;
};
CHECK_SIZEOF(BossSonicTarget::Impl, 0x18);

BossSonicTarget::Impl::Impl() {}

BossSonicTarget::Impl::~Impl() {}

void BossSonicTarget::Impl::Init(BossSonicTarget *parent, const boost::shared_ptr<Npc> &npc) {
    m_parent = parent;
    m_npc = npc;
    m_searchFlags = 0;

    boost::shared_ptr<Target> target = m_parent->GetTarget().lock();
    if (target) {
        u32 flags = target.get()->m_flags;
        target->SetFlagWord(flags | Target::Status::GroupGun | Target::Status::GroupPlayer |
                            Target::Status::Homing | Target::Status::Weapon |
                            Target::Status::LookAt);

        m_searchFlags = Target::Status::GroupMask & ~Target::Status::GroupPlayer;
        if (m_npc.get()->GetMissionType() == Mission::Type::Dark) {
            m_searchFlags |= Target::Status::DarkMission;
        } else {
            m_searchFlags |= Target::Status::HeroMission;
        }
    }
}

void BossSonicTarget::Impl::Update() {
    /* The original computes the parent's world forward direction and does not use it. */
    Vector3 forward = m_parent->TransformToWorld(Vector3(0.0f, 0.0f, -1.0f));

    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(TargetManager::Instance()->CreateSearchList());
    searchList->KeepFlags(m_searchFlags);
    searchList->ExcludeFlags(Target::Status::GroupPlayer);
    searchList->ExcludeTarget(m_parent->GetTarget());
    m_nearestTarget = searchList->FindNearest(m_npc.get()->m_position);
}

BossSonicTarget::BossSonicTarget(const boost::shared_ptr<Npc> &npc)
    : PlayerTargetBase(npc), m_impl(new Impl) {
    m_impl->Init(this, npc);
}

BossSonicTarget::~BossSonicTarget() {}

void BossSonicTarget::Update() {
    PlayerTargetBase::Update();
    RsMicroTimer();
    m_impl->Update();
    RsMicroTimer();
}

boost::weak_ptr<Target> BossSonicTarget::GetNearestTarget() {
    return m_impl->m_nearestTarget;
}

} // namespace Npc
} // namespace Player
