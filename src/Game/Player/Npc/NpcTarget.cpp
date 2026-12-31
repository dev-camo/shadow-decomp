/* Player::Npc::NpcTarget (file name inferred from the class name in RTTI). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/Npc/NpcTarget.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Common/Target.h"
#include "Game/Common/TargetManageTask.h"
#include "Game/System/RsFramework.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace Player {
namespace Npc {

/* Pimpl implementation of NpcTarget (0x18 bytes; class and member names inferred). */
class NpcTarget::Impl {
  public:
    /* Constructs the empty pointers; Init sets the other members. */
    Impl();
    ~Impl();

    /* Keeps parent and npc, and when the parent's own Target can be locked, gives it the side of
     * the NPC and assembles m_searchFlags (behaviour from the body). When the lock fails,
     * m_searchFlags stays 0 and Update's first filter keeps no target. On the locked path npc must
     * be live. */
    void Init(NpcTarget *parent, const boost::shared_ptr<Npc> &npc);
    /* Finds the target nearest to the NPC (behaviour from the body): one filter keeps the targets
     * whose flags share any bit with m_searchFlags (so a ring passes as well), then the targets on
     * the player's side and the parent's own Target are excluded. Keeps the result as a weak
     * pointer, which can expire after the search. */
    void Update();

    /* 0x00 */ NpcTarget *m_parent;
    /* 0x04 */ boost::shared_ptr<Npc> m_npc;
    /* 0x0C */ boost::weak_ptr<Target> m_nearestTarget;
    /* 0x14 */ u32 m_searchFlags;
};
CHECK_SIZEOF(NpcTarget::Impl, 0x18);

NpcTarget::Impl::Impl() {}

NpcTarget::Impl::~Impl() {}

void NpcTarget::Impl::Init(NpcTarget *parent, const boost::shared_ptr<Npc> &npc) {
    m_parent = parent;
    m_npc = npc;
    m_searchFlags = 0;

    boost::shared_ptr<Target> target = m_parent->GetTarget().lock();
    if (target) {
        u32 flags = target.get()->m_flags;
        /* The side by character; EnemyTarget gives the enemies of the three groups the same
         * bits. */
        u32 group;
        switch (m_npc->GetCharacter()) {
        case CHARACTER_EGG_MONITOR:
            group = Target::Status::GroupEgg;
            break;
        case CHARACTER_DOOMS_EYE:
            group = Target::Status::GroupBk;
            break;
        default:
            group = Target::Status::GroupGun | Target::Status::GroupPlayer;
            break;
        }
        flags |= group;
        target->SetFlagWord(flags);

        /* The other sides, rings, and the places of the NPC's own mission. Update keeps a target
         * that has any one of these bits. */
        m_searchFlags = Target::Status::GroupMask & ~Target::Status::GroupPlayer;
        m_searchFlags &= ~group;
        m_searchFlags |= Target::Status::LightDash;
        if (m_npc.get()->GetMissionType() == Mission::Type::Dark) {
            m_searchFlags |= Target::Status::DarkMission;
        } else {
            m_searchFlags |= Target::Status::HeroMission;
        }
    }
}

void NpcTarget::Impl::Update() {
    /* The original computes the parent's world forward direction and does not use it. */
    Vector3 forward = m_parent->TransformToWorld(Vector3(0.0f, 0.0f, -1.0f));

    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(TargetManager::Instance()->CreateSearchList());
    searchList->KeepFlags(m_searchFlags);
    searchList->ExcludeFlags(Target::Status::GroupPlayer);
    searchList->ExcludeTarget(m_parent->GetTarget());
    m_nearestTarget = searchList->FindNearest(m_npc.get()->m_position);
}

NpcTarget::NpcTarget(const boost::shared_ptr<Npc> &npc) : PlayerTargetBase(npc), m_impl(new Impl) {
    m_impl->Init(this, npc);
}

NpcTarget::~NpcTarget() {}

void NpcTarget::Update() {
    PlayerTargetBase::Update();
    RsMicroTimer();
    m_impl->Update();
    RsMicroTimer();
}

boost::weak_ptr<Target> NpcTarget::GetNearestTarget() {
    return m_impl->m_nearestTarget;
}

} // namespace Npc
} // namespace Player
