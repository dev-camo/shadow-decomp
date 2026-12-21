/* Player::Npc::SonicType::SonicTypeBehaviorFactory (class name from RTTI, with
 * Player::Behavior::Factory as its only base): the behaviour factory of the Sonic-type NPCs. The
 * file name is a placeholder after its first function. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/NpcSonicType.h"
#include "Game/Npc.h"
#include "Game/NpcBehaviorTable.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerBehaviorDamage.h"
#include "Game/PlayerBehaviorExternalControl.h"
#include "Game/PlayerBehaviorFall.h"
#include "Game/PlayerBehaviorFirstMeet.h"
#include "Game/PlayerBehaviorGround.h"
#include "Game/PlayerBehaviorGroundAttack.h"
#include "Game/PlayerBehaviorHide.h"
#include "Game/PlayerBehaviorHomingAttack.h"
#include "Game/PlayerBehaviorHomingJump.h"
#include "Game/PlayerBehaviorIdle.h"
#include "Game/PlayerBehaviorJump.h"
#include "Game/PlayerBehaviorJumpDash.h"
#include "Game/PlayerBehaviorLanding.h"
#include "Game/PlayerBehaviorLaunch.h"
#include "Game/PlayerBehaviorOttotto.h"
#include "Game/PlayerBehaviorSliding.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

using Player::PlayerBase;
using Player::Behavior::UnkBehaviorRecord_80521CC8;

namespace {

/* The behaviours a Sonic-type NPC can have (placeholder name). Create stops at the entry with id
 * kNpcBehaviorIdEnd; the constructor and destructor visit every entry, that one included. */
const UnkBehaviorEntry_804FA558 s_behaviors[] = {
    {0x00, &lbl_804B0518},  {0x01, &lbl_804B0000}, {0x05, &lbl_804B0694}, {0x06, &lbl_804B07A4},
    {0x02, &lbl_804AFDD0},  {0x03, &lbl_804B0858}, {0x04, &lbl_804B0988}, {0x20, &lbl_804AFD74},
    {0x17, &lbl_804B08A0},  {0x1E, &lbl_804AFA7C}, {0x19, &lbl_804B011C}, {0x08, &lbl_804B03E0},
    {0x09, &lbl_804B04CC},  {0x07, &lbl_804B0D08}, {0x23, &lbl_804D30E8}, {0x24, &lbl_804EC024},
    {kNpcBehaviorIdEnd, 0},
};

} // namespace

namespace Player {
namespace Npc {
namespace SonicType {

/* Makes the behaviours of a Sonic-type NPC from the table above. The constructor calls the
 * second function of every record that has one with the player, and the destructor the third.
 * Member names are inferred. */
class SonicTypeBehaviorFactory : public Behavior::Factory {
  public:
    SonicTypeBehaviorFactory(const boost::shared_ptr<PlayerBase> &player);
    virtual ~SonicTypeBehaviorFactory();
    /* Returns a new behaviour made by the record of id, with its weak pointer at 0x14 pointing at
     * itself, or an empty pointer when the table has no record for id or the record has no
     * creating function. Unchecked contract: a record's create never returns null, since the
     * result is dereferenced to set that weak pointer. */
    virtual boost::shared_ptr<Behavior::Behavior> Create(int id);

    /* 0x4 */ boost::shared_ptr<PlayerBase> m_player;
};
CHECK_SIZEOF(SonicTypeBehaviorFactory, 0xC);

SonicTypeBehaviorFactory::SonicTypeBehaviorFactory(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player) {
    for (u32 i = 0; i < sizeof(s_behaviors) / sizeof(s_behaviors[0]); i++) {
        const UnkBehaviorRecord_80521CC8 *record = s_behaviors[i].record;
        if (record != 0 && record->field_0x4 != 0) {
            record->field_0x4(m_player);
        }
    }
}

SonicTypeBehaviorFactory::~SonicTypeBehaviorFactory() {
    for (u32 i = 0; i < sizeof(s_behaviors) / sizeof(s_behaviors[0]); i++) {
        const UnkBehaviorRecord_80521CC8 *record = s_behaviors[i].record;
        if (record != 0 && record->field_0x8 != 0) {
            record->field_0x8(m_player);
        }
    }
}

/* Matching workaround: `FindBehaviorRecord` (name inferred) walks `s_behaviors` in the return
 * register and clears `r3` only after the loop, matching `SonicTypeBehaviorFactory::Create`
 * (USA 0x8029600C, 0xCC bytes). Control: writing the search inline inside `Create` clears the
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

boost::shared_ptr<Behavior::Behavior> SonicTypeBehaviorFactory::Create(int id) {
    const UnkBehaviorRecord_80521CC8 *record = FindBehaviorRecord(id);
    if (record != 0 && record->create != 0) {
        boost::shared_ptr<Behavior::Behavior> behavior(record->create(m_player));
        behavior->SetField0x14(behavior);
        return behavior;
    }
    return boost::shared_ptr<Behavior::Behavior>();
}

} // namespace SonicType
} // namespace Npc
} // namespace Player

boost::shared_ptr<Player::Behavior::Factory>
fn_80295DE4(const boost::shared_ptr<Player::Npc::Npc> &npc) {
    return boost::shared_ptr<Player::Behavior::Factory>(
        new Player::Npc::SonicType::SonicTypeBehaviorFactory(npc));
}
