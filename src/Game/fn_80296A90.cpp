/* Player::Npc::FlyType::FlyTypeBehaviorFactory (class name from RTTI, with
 * Player::Behavior::Factory as its only base): the behaviour factory of the flying NPCs. The
 * file name is a placeholder after its first function. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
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
using Player::Behavior::UnkBehaviorRecord_80521CC8;

namespace {

/* The behaviours a flying NPC can have (placeholder name). Create stops at the entry with id
 * kNpcBehaviorIdEnd; the constructor and destructor visit every entry, that one included. */
const UnkBehaviorEntry_804FA558 s_behaviors[] = {
    {0x00, &lbl_804D30A8},
    {0x23, &lbl_804D30E8},
    {0x24, &lbl_804EC024},
    {kNpcBehaviorIdEnd, 0},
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
    virtual boost::shared_ptr<Behavior::Behavior> Create(int id);

    /* 0x4 */ boost::shared_ptr<PlayerBase> m_player;
};
CHECK_SIZEOF(FlyTypeBehaviorFactory, 0xC);

FlyTypeBehaviorFactory::FlyTypeBehaviorFactory(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player) {
    for (u32 i = 0; i < sizeof(s_behaviors) / sizeof(s_behaviors[0]); i++) {
        const UnkBehaviorRecord_80521CC8 *record = s_behaviors[i].record;
        if (record != 0 && record->field_0x4 != 0) {
            record->field_0x4(m_player);
        }
    }
}

FlyTypeBehaviorFactory::~FlyTypeBehaviorFactory() {
    for (u32 i = 0; i < sizeof(s_behaviors) / sizeof(s_behaviors[0]); i++) {
        const UnkBehaviorRecord_80521CC8 *record = s_behaviors[i].record;
        if (record != 0 && record->field_0x8 != 0) {
            record->field_0x8(m_player);
        }
    }
}

/* Matching workaround: `FindBehaviorRecord` (name inferred) walks `s_behaviors` in the return
 * register and clears `r3` only after the loop, matching `FlyTypeBehaviorFactory::Create`
 * (USA 0x80296CB8, 0xCC bytes). Control: writing the search inline inside `Create` clears the
 * record pointer first and walks a copy of the table pointer (0xD0 bytes). Revisit if the
 * original lookup helper is identified. */
static inline const UnkBehaviorRecord_80521CC8 *FindBehaviorRecord(int id) {
    for (const UnkBehaviorEntry_804FA558 *entry = s_behaviors; entry->id < kNpcBehaviorIdEnd;
         entry++) {
        if (entry->id == id) {
            return entry->record;
        }
    }
    return 0;
}

boost::shared_ptr<Behavior::Behavior> FlyTypeBehaviorFactory::Create(int id) {
    const UnkBehaviorRecord_80521CC8 *record = FindBehaviorRecord(id);
    if (record != 0 && record->create != 0) {
        boost::shared_ptr<Behavior::Behavior> behavior(record->create(m_player));
        behavior->SetField0x14(behavior);
        return behavior;
    }
    return boost::shared_ptr<Behavior::Behavior>();
}

} // namespace FlyType
} // namespace Npc
} // namespace Player

boost::shared_ptr<Player::Behavior::Factory>
fn_80296A90(const boost::shared_ptr<Player::Npc::Npc> &npc) {
    return boost::shared_ptr<Player::Behavior::Factory>(
        new Player::Npc::FlyType::FlyTypeBehaviorFactory(npc));
}
