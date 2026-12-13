/* Player::Npc::NpcTarget (file name inferred from the class name in RTTI). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/NpcTarget.h"
#include "Game/Npc.h"
#include "Game/Target.h"
#include "Game/TargetManageTask.h"
#include "Game/fn_80051A94.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace Player {
namespace Npc {

/* Pimpl implementation of NpcTarget (0x18 bytes; placeholder name after its constructor). */
class UnkNpcTargetImpl_802074E0 {
  public:
    /* Constructs the empty pointers; Init sets the other members. */
    UnkNpcTargetImpl_802074E0();
    ~UnkNpcTargetImpl_802074E0();

    /* Keeps parent and npc, and when the parent's own Target can be locked, gives it the target
     * kind of the NPC and assembles m_searchFlags (behaviour from the body). When the lock fails,
     * m_searchFlags stays 0 and Update's first filter keeps no target. On the locked path npc must
     * be live, and so must the object at 0x290 of the NPC, which fn_80073A08 reads without a null
     * check. */
    void Init(NpcTarget *parent, const boost::shared_ptr<Npc> &npc);
    /* Finds the target nearest to the NPC (behaviour from the body): one filter keeps the
     * targets whose flags share any bit with m_searchFlags (so a target sharing only bit 0x8
     * passes), then the targets with bit 0x80000 and the parent's own Target are excluded. Keeps
     * the result as a weak pointer, which can expire after the search. */
    void Update();

    /* 0x00 */ NpcTarget *m_parent;
    /* 0x04 */ boost::shared_ptr<Npc> m_npc;
    /* 0x0C */ boost::weak_ptr<Target> m_nearestTarget;
    /* 0x14 */ u32 m_searchFlags;
};
CHECK_SIZEOF(UnkNpcTargetImpl_802074E0, 0x18);

UnkNpcTargetImpl_802074E0::UnkNpcTargetImpl_802074E0() {}

/* Matching workaround: #pragma auto_inline on keeps
 * boost::checked_delete<UnkNpcTargetImpl_802074E0> out of line in scoped_ptr::~scoped_ptr under
 * -inline noauto (same pattern as PlayerShadowTarget.cpp); without it the scoped_ptr destructor
 * and checked_delete differ (measured). Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
UnkNpcTargetImpl_802074E0::~UnkNpcTargetImpl_802074E0() {}
#pragma auto_inline reset

void UnkNpcTargetImpl_802074E0::Init(NpcTarget *parent, const boost::shared_ptr<Npc> &npc) {
    m_parent = parent;
    m_npc = npc;
    m_searchFlags = 0;

    boost::shared_ptr<Target> target = m_parent->fn_80206574().lock();
    if (target.get() != 0) {
        u32 flags = target.get()->m_flags;
        /* The kind bit by character id (GetField0x64): 11 and 12 are the ids whose NpcNameDisplay
         * projects are Mchara_eggman and MChara_doomeye. The meaning of the bits is unknown;
         * EnemyTarget gives enemies the same three bits 0x10000, 0x20000 and 0x40000. */
        u32 kind;
        switch (m_npc->GetField0x64()) {
        case 11:
            kind = 0x40000;
            break;
        case 12:
            kind = 0x20000;
            break;
        default:
            kind = 0x90000;
            break;
        }
        flags |= kind;
        target->SetFlagWord(flags);

        /* The search mask: the other kind bits of 0x78000, bit 0x8, and 0x400000 or 0x200000
         * by fn_80073A08. Update keeps a target that has any one of these bits. */
        m_searchFlags = 0x78000;
        m_searchFlags &= ~kind;
        m_searchFlags |= 0x8;
        if (m_npc.get()->fn_80073A08() == 0) {
            m_searchFlags |= 0x400000;
        } else {
            m_searchFlags |= 0x200000;
        }
    }
}

void UnkNpcTargetImpl_802074E0::Update() {
    /* The original computes the parent's world forward direction and does not use it. */
    Fn8040Vector3 forward = m_parent->UnkSlot9(Fn8040Vector3(0.0f, 0.0f, -1.0f));

    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(UnkTargetManagerSingleton_80060058::Instance()->CreateSearchList());
    searchList->KeepFlags(m_searchFlags);
    searchList->ExcludeFlags(0x80000);
    searchList->ExcludeTarget(m_parent->fn_80206574());
    m_nearestTarget = searchList->FindNearest(m_npc.get()->m_position);
}

NpcTarget::NpcTarget(const boost::shared_ptr<Npc> &npc)
    : PlayerTargetBase(npc), m_impl(new UnkNpcTargetImpl_802074E0) {
    m_impl->Init(this, npc);
}

NpcTarget::~NpcTarget() {}

void NpcTarget::UnkSlot1() {
    PlayerTargetBase::UnkSlot1();
    fn_80051A94();
    m_impl->Update();
    fn_80051A94();
}

boost::weak_ptr<Target> NpcTarget::UnkSlot8() {
    return m_impl->m_nearestTarget;
}

} // namespace Npc
} // namespace Player
