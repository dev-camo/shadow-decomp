/* Game/NpcWatch.cpp (file name inferred from NpcWatch::Watch RTTI; USA (GUPE8P)
 * 0x80075E30..0x80076218). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/NpcWatch.h"
#include "Game/Npc.h"
#include "Game/NpcManage.h"
#include "Game/Task.h"
#include "Game/UnkManager_8006F754.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace NpcWatch {

/* Holds a weak pointer to an NPC; marks itself finished once the NPC expires, and when destroyed
 * removes any still-live NPC from UnkManager_8006F754's list. */
class Watch : public Task {
  public:
    Watch(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &npc);
    virtual ~Watch();
    virtual void Update(float dt);

    /* 0x28 */ boost::weak_ptr<Player::Npc::Npc> m_npc; /* name inferred */
};
CHECK_SIZEOF(Watch, 0x30);

Watch::Watch(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &npc)
    : Task(parent), m_npc(npc) {
    m_name = "Npc::Watch";
}

Watch::~Watch() {
    /* Identity dynamic_pointer_cast<Npc, Npc> is original: the binary keeps its out-of-line
     * instantiation at USA (GUPE8P) 0x80076180 and calls it here. */
    boost::shared_ptr<Player::Npc::Npc> npc =
        boost::dynamic_pointer_cast<Player::Npc::Npc>(m_npc.lock());
    if (npc.get() != 0) {
        fn_80074CE8(UnkManager_8006F754::Instance(), npc);
    }
}

void Watch::Update(float) {
    if (m_npc.expired()) {
        m_flags |= 1;
    }
}

} // namespace NpcWatch

Task *fn_80075E30(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &npc) {
    return new NpcWatch::Watch(parent, npc);
}
