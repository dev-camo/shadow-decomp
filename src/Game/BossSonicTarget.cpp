/* Player::Npc::BossSonicTarget, the target object of Boss Sonic (file name inferred from the
 * class name in RTTI). It follows Player::Npc::NpcTarget (Game/NpcTarget.cpp) with a different
 * target kind and search mask. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/BossSonic.h"
#include "Game/Npc.h"
#include "Game/Target.h"
#include "Game/TargetManageTask.h"
#include "Game/RsFramework.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace Player {
namespace Npc {

/* Pimpl implementation of BossSonicTarget (0x18 bytes; class and member names inferred). */
struct BossSonicTarget::Impl {
    /* Constructs the empty pointers; Init sets the other members. */
    Impl();
    ~Impl();

    /* Keeps parent and npc, and when the parent's own Target can be locked, sets its flag bits
     * 0x90000 and 0x2C00 and assembles m_searchFlags: 0x78000 with 0x400000 or 0x200000 by
     * fn_80073A08 (behaviour from the body; the meaning of the bits is unknown). When the lock
     * fails, m_searchFlags stays 0 and Update keeps no target. On the locked path npc must be
     * live, and so must the object at 0x290 of the NPC, which fn_80073A08 reads without a null
     * check. */
    void Init(BossSonicTarget *parent, const boost::shared_ptr<Npc> &npc);
    /* Finds the target nearest to Boss Sonic (behaviour from the body): one filter keeps the
     * targets whose flags share any bit with m_searchFlags, then the targets with bit 0x80000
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
    if (target.get() != 0) {
        u32 flags = target.get()->m_flags;
        target->SetFlagWord(flags | 0x90000 | 0x2C00);

        m_searchFlags = 0x78000;
        if (m_npc.get()->fn_80073A08() == MISSION_DARK) {
            m_searchFlags |= 0x400000;
        } else {
            m_searchFlags |= 0x200000;
        }
    }
}

void BossSonicTarget::Impl::Update() {
    /* The original computes the parent's world forward direction and does not use it. */
    Vector3 forward = m_parent->TransformToWorld(Vector3(0.0f, 0.0f, -1.0f));

    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(UnkTargetManager_80060058::Instance()->CreateSearchList());
    searchList->KeepFlags(m_searchFlags);
    searchList->ExcludeFlags(0x80000);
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
