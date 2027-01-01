/* Player::Shadow::ShadowBehavior (class name from RTTI): the factory of Shadow's behaviours and the
 * table of their descriptors. The file name is inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerShadowBehavior.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBehaviorAirAttack.h"
#include "Game/Player/PlayerBehaviorChaosBlast.h"
#include "Game/Player/PlayerBehaviorChaosControl.h"
#include "Game/Player/PlayerBehaviorDamage.h"
#include "Game/Player/PlayerBehaviorDarkSpin.h"
#include "Game/Player/PlayerBehaviorDead.h"
#include "Game/Player/PlayerBehaviorDriveVehicle.h"
#include "Game/Player/PlayerBehaviorEdgeHang.h"
#include "Game/Player/PlayerBehaviorElectricCircuit.h"
#include "Game/Player/PlayerBehaviorExternalControl.h"
#include "Game/Player/PlayerBehaviorFall.h"
#include "Game/Player/PlayerBehaviorGrind.h"
#include "Game/Player/PlayerBehaviorGround.h"
#include "Game/Player/PlayerBehaviorGroundAttack.h"
#include "Game/Player/PlayerBehaviorHomingAttack.h"
#include "Game/Player/PlayerBehaviorHomingJump.h"
#include "Game/Player/PlayerBehaviorIdle.h"
#include "Game/Player/PlayerBehaviorJump.h"
#include "Game/Player/PlayerBehaviorJumpDash.h"
#include "Game/Player/PlayerBehaviorLanding.h"
#include "Game/Player/PlayerBehaviorLaunch.h"
#include "Game/Player/PlayerBehaviorLightDash.h"
#include "Game/Player/PlayerBehaviorLineHang.h"
#include "Game/Player/PlayerBehaviorOttotto.h"
#include "Game/Player/PlayerBehaviorPickupObject.h"
#include "Game/Player/PlayerBehaviorPickupWeapon.h"
#include "Game/Player/PlayerBehaviorSliding.h"
#include "Game/Player/PlayerBehaviorSomethingHang.h"
#include "Game/Player/PlayerBehaviorSpinDash.h"
#include "Game/Player/PlayerBehaviorStream.h"
#include "Game/Player/PlayerBehaviorThrow.h"
#include "Game/Player/PlayerBehaviorTurnOver.h"
#include "Game/Player/PlayerBehaviorWallHang.h"
#include "Game/Player/PlayerBehaviorWallJump.h"
#include "Game/Player/PlayerBehaviorSuper.h"

namespace Player {
namespace Shadow {

/* The behaviours' descriptors by id (name inferred). The last two, for Hide and FirstMeet, which
 * only NPCs have, are null. */
static const Behavior::BehaviorDesc *s_behaviorDescs[Behavior::Type::Max] = {
    &Behavior::g_idleBehaviorDesc,
    &Behavior::g_groundBehaviorDesc,
    &Behavior::g_fallBehaviorDesc,
    &Behavior::g_landingBehaviorDesc,
    &Behavior::g_ottottoBehaviorDesc,
    &Behavior::g_jumpBehaviorDesc,
    &Behavior::g_jumpDashBehaviorDesc,
    &Behavior::g_slidingBehaviorDesc,
    &Behavior::g_homingAttackBehaviorDesc,
    &Behavior::g_homingJumpBehaviorDesc,
    &Behavior::g_throwBehaviorDesc,
    &Behavior::g_turnOverBehaviorDesc,
    &Behavior::g_edgeHangBehaviorDesc,
    &Behavior::g_wallHangBehaviorDesc,
    &Behavior::g_lineHangBehaviorDesc,
    &Behavior::g_somethingHangBehaviorDesc,
    &Behavior::g_wallJumpBehaviorDesc,
    &Behavior::g_grindBehaviorDesc,
    &Behavior::g_spinDashBehaviorDesc,
    &Behavior::g_darkSpinBehaviorDesc,
    &Behavior::g_lightDashBehaviorDesc,
    &Behavior::g_pickupObjectBehaviorDesc,
    &Behavior::g_pickupWeaponBehaviorDesc,
    &Behavior::g_launchBehaviorDesc,
    &Behavior::g_streamBehaviorDesc,
    &Behavior::g_groundAttackBehaviorDesc,
    &Behavior::g_airAttackBehaviorDesc,
    &Behavior::g_driveVehicleBehaviorDesc,
    &Behavior::g_chaosBlastBehaviorDesc,
    &Behavior::g_chaosControlBehaviorDesc,
    &Behavior::g_damageBehaviorDesc,
    &Behavior::g_deadBehaviorDesc,
    &Behavior::g_externalControlBehaviorDesc,
    &Behavior::g_electricCircuitBehaviorDesc,
    &Behavior::g_superBehaviorDesc,
};

ShadowBehavior::ShadowBehavior(const boost::shared_ptr<PlayerBase> &player) : m_player(player) {
    for (int i = 0; i < Behavior::Type::Max; i++) {
        const Behavior::BehaviorDesc *desc = s_behaviorDescs[i];
        if (desc && desc->onFactoryCreate) {
            desc->onFactoryCreate(m_player);
        }
    }
}

ShadowBehavior::~ShadowBehavior() {
    for (int i = 0; i < Behavior::Type::Max; i++) {
        const Behavior::BehaviorDesc *desc = s_behaviorDescs[i];
        if (desc && desc->onFactoryDestroy) {
            desc->onFactoryDestroy(m_player);
        }
    }
}

boost::shared_ptr<Behavior::Behavior> ShadowBehavior::Create(Behavior::Type::Id id) {
    if (m_player->m_status.Test(PlayerStatus::SuperFlight)) {
        switch (id) {
        case Behavior::Type::Idle:
        case Behavior::Type::Fall:
        case Behavior::Type::Landing:
            id = Behavior::Type::Super;
            break;
        }
    }

    const Behavior::BehaviorDesc *desc = s_behaviorDescs[id];
    if (desc && desc->create) {
        boost::shared_ptr<Behavior::Behavior> behavior(desc->create(m_player));
        behavior->SetSelf(behavior);
        return behavior;
    }
    return boost::shared_ptr<Behavior::Behavior>();
}

boost::shared_ptr<Behavior::Factory>
CreateBehaviorFactory(const boost::shared_ptr<PlayerBase> &player) {
    return boost::shared_ptr<Behavior::Factory>(new ShadowBehavior(player));
}

} // namespace Shadow
} // namespace Player
