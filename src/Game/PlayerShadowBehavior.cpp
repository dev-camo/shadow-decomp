/* Player::Shadow::ShadowBehavior (class name from RTTI): the factory of Shadow's behaviours, and
 * the table of behaviour records it reads. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/PlayerShadowBehavior.h"
#include "Game/Player.h"
#include "Game/PlayerBehaviorAirAttack.h"
#include "Game/PlayerBehaviorChaosBlast.h"
#include "Game/PlayerBehaviorChaosControl.h"
#include "Game/PlayerBehaviorDamage.h"
#include "Game/PlayerBehaviorDarkSpin.h"
#include "Game/PlayerBehaviorDead.h"
#include "Game/PlayerBehaviorDriveVehicle.h"
#include "Game/PlayerBehaviorEdgeHang.h"
#include "Game/PlayerBehaviorElectricCircuit.h"
#include "Game/PlayerBehaviorExternalControl.h"
#include "Game/PlayerBehaviorFall.h"
#include "Game/PlayerBehaviorGrind.h"
#include "Game/PlayerBehaviorGround.h"
#include "Game/PlayerBehaviorGroundAttack.h"
#include "Game/PlayerBehaviorHomingAttack.h"
#include "Game/PlayerBehaviorHomingJump.h"
#include "Game/PlayerBehaviorIdle.h"
#include "Game/PlayerBehaviorJump.h"
#include "Game/PlayerBehaviorJumpDash.h"
#include "Game/PlayerBehaviorLanding.h"
#include "Game/PlayerBehaviorLaunch.h"
#include "Game/PlayerBehaviorLightDash.h"
#include "Game/PlayerBehaviorLineHang.h"
#include "Game/PlayerBehaviorOttotto.h"
#include "Game/PlayerBehaviorPickupObject.h"
#include "Game/PlayerBehaviorPickupWeapon.h"
#include "Game/PlayerBehaviorSliding.h"
#include "Game/PlayerBehaviorSomethingHang.h"
#include "Game/PlayerBehaviorSpinDash.h"
#include "Game/PlayerBehaviorStream.h"
#include "Game/PlayerBehaviorThrow.h"
#include "Game/PlayerBehaviorTurnOver.h"
#include "Game/PlayerBehaviorWallHang.h"
#include "Game/PlayerBehaviorWallJump.h"
#include "Game/Super.h"

namespace Player {
namespace Shadow {

/* The number of entries of the behaviour table (name inferred): the constructor and the
 * destructor of ShadowBehavior visit this many. */
static const int kBehaviorTableSize = 37;

/* The behaviours' descriptors by id (name inferred). The last two, for Hide and FirstMeet, which
 * only NPCs have, are null. */
static const Behavior::BehaviorDesc *s_behaviorDescs[kBehaviorTableSize] = {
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
    for (int i = 0; i < kBehaviorTableSize; i++) {
        const Behavior::BehaviorDesc *desc = s_behaviorDescs[i];
        if (desc != 0 && desc->onFactoryCreate != 0) {
            desc->onFactoryCreate(m_player);
        }
    }
}

ShadowBehavior::~ShadowBehavior() {
    for (int i = 0; i < kBehaviorTableSize; i++) {
        const Behavior::BehaviorDesc *desc = s_behaviorDescs[i];
        if (desc != 0 && desc->onFactoryDestroy != 0) {
            desc->onFactoryDestroy(m_player);
        }
    }
}

boost::shared_ptr<Behavior::Behavior> ShadowBehavior::Create(int id) {
    if (m_player->m_status.Test(PlayerStatus::SuperFlight)) {
        switch (id) {
        case 0:
        case 2:
        case 3:
            /* Player::Behavior::Super's id. */
            id = 0x22;
            break;
        }
    }

    const Behavior::BehaviorDesc *desc = s_behaviorDescs[id];
    if (desc != 0 && desc->create != 0) {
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
