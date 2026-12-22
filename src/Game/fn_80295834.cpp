/* Player::Npc::BossSonicTarget, the target object of Boss Sonic (class name from RTTI). The file
 * name is a placeholder after its first function. It follows Player::Npc::NpcTarget
 * (Game/NpcTarget.cpp) with a different target kind and search mask. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/BossSonic.h"
#include "Game/Npc.h"
#include "Game/Target.h"
#include "Game/TargetManageTask.h"
#include "Game/fn_80051A94.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace Player {
namespace Npc {

/* Pimpl implementation of BossSonicTarget (0x18 bytes; placeholder name after its constructor).
 * Member names are inferred. */
struct UnkObject_80295DA8 {
    /* Constructs the empty pointers; Init sets the other members. */
    UnkObject_80295DA8();
    ~UnkObject_80295DA8();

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
CHECK_SIZEOF(UnkObject_80295DA8, 0x18);

UnkObject_80295DA8::UnkObject_80295DA8() {}

/* Matching workaround: #pragma auto_inline on keeps
 * boost::checked_delete<UnkObject_80295DA8> out of line in scoped_ptr::~scoped_ptr under
 * -inline noauto (same pattern as NpcTarget.cpp and PlayerShadowTarget.cpp). Without it the
 * out-of-line copy (USA (GUPE8P) 0x8029594C) is inlined and the scoped_ptr destructor grows from
 * 0x4C to 0x50 bytes (measured). Revisit with those files. */
#pragma auto_inline on
UnkObject_80295DA8::~UnkObject_80295DA8() {}
#pragma auto_inline reset

void UnkObject_80295DA8::Init(BossSonicTarget *parent, const boost::shared_ptr<Npc> &npc) {
    m_parent = parent;
    m_npc = npc;
    m_searchFlags = 0;

    boost::shared_ptr<Target> target = m_parent->fn_80206574().lock();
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

void UnkObject_80295DA8::Update() {
    /* The original computes the parent's world forward direction and does not use it. */
    Fn8040Vector3 forward = m_parent->UnkSlot9(Fn8040Vector3(0.0f, 0.0f, -1.0f));

    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(UnkTargetManagerSingleton_80060058::Instance()->CreateSearchList());
    searchList->KeepFlags(m_searchFlags);
    searchList->ExcludeFlags(0x80000);
    searchList->ExcludeTarget(m_parent->fn_80206574());
    m_nearestTarget = searchList->FindNearest(m_npc.get()->m_position);
}

BossSonicTarget::BossSonicTarget(const boost::shared_ptr<Npc> &npc)
    : PlayerTargetBase(npc), field_0x18(new UnkObject_80295DA8) {
    field_0x18->Init(this, npc);
}

BossSonicTarget::~BossSonicTarget() {}

void BossSonicTarget::UnkSlot1() {
    PlayerTargetBase::UnkSlot1();
    fn_80051A94();
    field_0x18->Update();
    fn_80051A94();
}

boost::weak_ptr<Target> BossSonicTarget::UnkSlot8() {
    return field_0x18->m_nearestTarget;
}

} // namespace Npc
} // namespace Player
