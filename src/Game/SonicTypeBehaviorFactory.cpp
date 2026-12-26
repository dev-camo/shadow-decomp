/* Player::Npc::SonicType::SonicTypeBehaviorFactory (class name from RTTI, with
 * Player::Behavior::Factory as its only base): the behaviour factory of the Sonic-type NPCs. The
 * file name is inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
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
using Player::Behavior::BehaviorDesc;

namespace {

/* The behaviours a Sonic-type NPC can have (name inferred). Create stops at the entry with id
 * kNpcBehaviorIdEnd; the constructor and destructor visit every entry, that one included. */
const NpcBehaviorEntry s_behaviors[] = {
    {Player::Behavior::Type::Idle, &Player::Behavior::g_idleBehaviorDesc},
    {Player::Behavior::Type::Ground, &Player::Behavior::g_groundBehaviorDesc},
    {Player::Behavior::Type::Jump, &Player::Behavior::g_jumpBehaviorDesc},
    {Player::Behavior::Type::JumpDash, &Player::Behavior::g_jumpDashBehaviorDesc},
    {Player::Behavior::Type::Fall, &Player::Behavior::g_fallBehaviorDesc},
    {Player::Behavior::Type::Landing, &Player::Behavior::g_landingBehaviorDesc},
    {Player::Behavior::Type::Ottotto, &Player::Behavior::g_ottottoBehaviorDesc},
    {Player::Behavior::Type::ExternalControl, &Player::Behavior::g_externalControlBehaviorDesc},
    {Player::Behavior::Type::Launch, &Player::Behavior::g_launchBehaviorDesc},
    {Player::Behavior::Type::Damage, &Player::Behavior::g_damageBehaviorDesc},
    {Player::Behavior::Type::GroundAttack, &Player::Behavior::g_groundAttackBehaviorDesc},
    {Player::Behavior::Type::HomingAttack, &Player::Behavior::g_homingAttackBehaviorDesc},
    {Player::Behavior::Type::HomingJump, &Player::Behavior::g_homingJumpBehaviorDesc},
    {Player::Behavior::Type::Sliding, &Player::Behavior::g_slidingBehaviorDesc},
    {Player::Behavior::Type::Hide, &Player::Behavior::g_hideBehaviorDesc},
    {Player::Behavior::Type::FirstMeet, &Player::Behavior::g_firstMeetBehaviorDesc},
    {Player::Behavior::Type::Max, 0},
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
    virtual boost::shared_ptr<Behavior::Behavior> Create(Behavior::Type::Id id);

    /* 0x4 */ boost::shared_ptr<PlayerBase> m_player;
};
CHECK_SIZEOF(SonicTypeBehaviorFactory, 0xC);

SonicTypeBehaviorFactory::SonicTypeBehaviorFactory(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player) {
    for (u32 i = 0; i < sizeof(s_behaviors) / sizeof(s_behaviors[0]); i++) {
        const BehaviorDesc *desc = s_behaviors[i].desc;
        if (desc != 0 && desc->onFactoryCreate != 0) {
            desc->onFactoryCreate(m_player);
        }
    }
}

SonicTypeBehaviorFactory::~SonicTypeBehaviorFactory() {
    for (u32 i = 0; i < sizeof(s_behaviors) / sizeof(s_behaviors[0]); i++) {
        const BehaviorDesc *desc = s_behaviors[i].desc;
        if (desc != 0 && desc->onFactoryDestroy != 0) {
            desc->onFactoryDestroy(m_player);
        }
    }
}

/* Matching workaround: `FindBehaviorDesc` (name inferred) walks `s_behaviors` in the return
 * register and clears `r3` only after the loop, matching `SonicTypeBehaviorFactory::Create` (USA
 * 0x8029600C, 0xCC bytes). Control: writing the search inline inside `Create` clears the record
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

boost::shared_ptr<Behavior::Behavior> SonicTypeBehaviorFactory::Create(Behavior::Type::Id id) {
    const BehaviorDesc *desc = FindBehaviorDesc(id);
    if (desc != 0 && desc->create != 0) {
        boost::shared_ptr<Behavior::Behavior> behavior(desc->create(m_player));
        behavior->SetSelf(behavior);
        return behavior;
    }
    return boost::shared_ptr<Behavior::Behavior>();
}

boost::shared_ptr<Behavior::Factory> CreateBehaviorFactory(const boost::shared_ptr<Npc> &npc) {
    return boost::shared_ptr<Behavior::Factory>(new SonicTypeBehaviorFactory(npc));
}

} // namespace SonicType
} // namespace Npc
} // namespace Player
