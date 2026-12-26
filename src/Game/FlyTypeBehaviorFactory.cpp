/* Player::Npc::FlyType::FlyTypeBehaviorFactory (class name from RTTI, with
 * Player::Behavior::Factory as its only base): the behaviour factory of the flying NPCs. The file
 * name is inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/NpcFlyType.h"
#include "Game/Npc.h"
#include "Game/NpcBehaviorTable.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerBehaviorFirstMeet.h"
#include "Game/PlayerBehaviorFly.h"
#include "Game/PlayerBehaviorHide.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

using Player::PlayerBase;
using Player::Behavior::BehaviorDesc;

namespace {

/* The behaviours a flying NPC can have (name inferred). Create stops at the entry with id
 * kNpcBehaviorIdEnd; the constructor and destructor visit every entry, that one included. */
const NpcBehaviorEntry s_behaviors[] = {
    {Player::Behavior::Type::Idle, &Player::Behavior::g_flyBehaviorDesc},
    {Player::Behavior::Type::Hide, &Player::Behavior::g_hideBehaviorDesc},
    {Player::Behavior::Type::FirstMeet, &Player::Behavior::g_firstMeetBehaviorDesc},
    {Player::Behavior::Type::Max, 0},
};

} // namespace

namespace Player {
namespace Npc {
namespace FlyType {

/* Makes the behaviours of a flying NPC from the table above. The constructor calls the
 * second function of every record that has one with the player, and the destructor the third.
 * Member names are inferred. */
class FlyTypeBehaviorFactory : public Behavior::Factory {
  public:
    FlyTypeBehaviorFactory(const boost::shared_ptr<PlayerBase> &player);
    virtual ~FlyTypeBehaviorFactory();
    /* Returns a new behaviour made by the record of id, with its weak pointer at 0x14 pointing at
     * itself, or an empty pointer when the table has no record for id or the record has no
     * creating function. Unchecked contract: a record's create never returns null, since the
     * result is dereferenced to set that weak pointer. */
    virtual boost::shared_ptr<Behavior::Behavior> Create(Behavior::Type::Id id);

    /* 0x4 */ boost::shared_ptr<PlayerBase> m_player;
};
CHECK_SIZEOF(FlyTypeBehaviorFactory, 0xC);

FlyTypeBehaviorFactory::FlyTypeBehaviorFactory(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player) {
    for (u32 i = 0; i < sizeof(s_behaviors) / sizeof(s_behaviors[0]); i++) {
        const BehaviorDesc *desc = s_behaviors[i].desc;
        if (desc != 0 && desc->onFactoryCreate != 0) {
            desc->onFactoryCreate(m_player);
        }
    }
}

FlyTypeBehaviorFactory::~FlyTypeBehaviorFactory() {
    for (u32 i = 0; i < sizeof(s_behaviors) / sizeof(s_behaviors[0]); i++) {
        const BehaviorDesc *desc = s_behaviors[i].desc;
        if (desc != 0 && desc->onFactoryDestroy != 0) {
            desc->onFactoryDestroy(m_player);
        }
    }
}

/* Matching workaround: `FindBehaviorDesc` (name inferred) walks `s_behaviors` in the return
 * register and clears `r3` only after the loop, matching `FlyTypeBehaviorFactory::Create` (USA
 * 0x80296CB8, 0xCC bytes). Control: writing the search inline inside `Create` clears the record
 * pointer first and walks a copy of the table pointer (0xD0 bytes). Revisit if the original lookup
 * helper is identified. */
static inline const BehaviorDesc *FindBehaviorDesc(Behavior::Type::Id id) {
    for (const NpcBehaviorEntry *entry = s_behaviors; entry->id < Behavior::Type::Max; entry++) {
        if (entry->id == id) {
            return entry->desc;
        }
    }
    return 0;
}

boost::shared_ptr<Behavior::Behavior> FlyTypeBehaviorFactory::Create(Behavior::Type::Id id) {
    const BehaviorDesc *desc = FindBehaviorDesc(id);
    if (desc != 0 && desc->create != 0) {
        boost::shared_ptr<Behavior::Behavior> behavior(desc->create(m_player));
        behavior->SetSelf(behavior);
        return behavior;
    }
    return boost::shared_ptr<Behavior::Behavior>();
}

boost::shared_ptr<Behavior::Factory> CreateBehaviorFactory(const boost::shared_ptr<Npc> &npc) {
    return boost::shared_ptr<Behavior::Factory>(new FlyTypeBehaviorFactory(npc));
}

} // namespace FlyType
} // namespace Npc
} // namespace Player
