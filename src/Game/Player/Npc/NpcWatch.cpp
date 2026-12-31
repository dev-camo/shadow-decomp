/* NpcWatch.cpp (file name inferred from NpcWatch::Watch RTTI; USA (GUPE8P)
 * 0x80075E30..0x80076218). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/Npc/NpcWatch.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/Npc/NpcManage.h"
#include "Game/System/Task.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace NpcWatch {

/* Holds a weak pointer to an NPC; marks itself finished once the NPC expires, and when destroyed
 * removes any still-live NPC from NpcManager's list. */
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
    if (npc) {
        NpcManager::Instance()->Unregister(npc);
    }
}

void Watch::Update(float) {
    if (m_npc.expired()) {
        Finish();
    }
}

Task *Create(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &npc) {
    return new Watch(parent, npc);
}

} // namespace NpcWatch
