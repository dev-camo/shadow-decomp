/* Player::Npc::SonicType::SonicTypeBehaviorFactory (class name from RTTI, with
 * Player::Behavior::Factory as its only base): the behaviour factory of the Sonic-type NPCs. The
 * file name is inferred from the class, with the prefix Npc (see NpcBehaviorFirstMeet.cpp).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Player/Npc/NpcSonicType.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/Npc/NpcBehaviorTable.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerBehaviorDamage.h"
#include "Game/Player/PlayerBehaviorExternalControl.h"
#include "Game/Player/PlayerBehaviorFall.h"
#include "Game/Player/Npc/NpcBehaviorFirstMeet.h"
#include "Game/Player/PlayerBehaviorGround.h"
#include "Game/Player/PlayerBehaviorGroundAttack.h"
#include "Game/Player/Npc/NpcBehaviorHide.h"
#include "Game/Player/PlayerBehaviorHomingAttack.h"
#include "Game/Player/PlayerBehaviorHomingJump.h"
#include "Game/Player/PlayerBehaviorIdle.h"
#include "Game/Player/PlayerBehaviorJump.h"
#include "Game/Player/PlayerBehaviorJumpDash.h"
#include "Game/Player/PlayerBehaviorLanding.h"
#include "Game/Player/PlayerBehaviorLaunch.h"
#include "Game/Player/PlayerBehaviorOttotto.h"
#include "Game/Player/PlayerBehaviorSliding.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

using Player::PlayerBase;
using Player::Behavior::BehaviorDesc;

namespace {

/* The behaviours that a Sonic-type NPC can have (name inferred). Create stops at the last entry;
 * the constructor and the destructor visit it too. */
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

/* Makes the behaviours of a Sonic-type NPC from the table above. The constructor calls
 * onFactoryCreate of each descriptor that has one, the destructor onFactoryDestroy. The member's
 * name is inferred. */
class SonicTypeBehaviorFactory : public Behavior::Factory {
  public:
    SonicTypeBehaviorFactory(const boost::shared_ptr<PlayerBase> &player);
    virtual ~SonicTypeBehaviorFactory();
    /* Returns a new behaviour, or an empty pointer when the table has no entry for id. The
     * descriptor's create must not return null (unchecked). */
    virtual boost::shared_ptr<Behavior::Behavior> Create(Behavior::Type::Id id);

    /* 0x4 */ boost::shared_ptr<PlayerBase> m_player;
};
CHECK_SIZEOF(SonicTypeBehaviorFactory, 0xC);

SonicTypeBehaviorFactory::SonicTypeBehaviorFactory(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player) {
    for (int i = 0; i < sizeof(s_behaviors) / sizeof(s_behaviors[0]); i++) {
        const BehaviorDesc *desc = s_behaviors[i].desc;
        if (desc && desc->onFactoryCreate) {
            desc->onFactoryCreate(m_player);
        }
    }
}

SonicTypeBehaviorFactory::~SonicTypeBehaviorFactory() {
    for (int i = 0; i < sizeof(s_behaviors) / sizeof(s_behaviors[0]); i++) {
        const BehaviorDesc *desc = s_behaviors[i].desc;
        if (desc && desc->onFactoryDestroy) {
            desc->onFactoryDestroy(m_player);
        }
    }
}

/* Matching workaround: `FindBehaviorDesc` (name inferred) walks `s_behaviors` in the return
 * register and clears `r3` only after the loop, matching `SonicTypeBehaviorFactory::Create` (USA
 * (GUPE8P) 0x8029600C, 0xCC bytes). Control: writing the search inline inside `Create` clears the
 * record pointer first and walks a copy of the table pointer (0xD0 bytes). Revisit if the original
 * lookup helper is identified. */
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
    if (desc && desc->create) {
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
