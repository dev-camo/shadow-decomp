/* Heat barrier effect task (USA (GUPE8P) 0x8033FBA0..0x8034064C; file name and anonymous
 * HeatEffect class name from RTTI at 0x80510D70). */
#include "Game/Player/PlayerBarrierHeatEffect.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerOption.h"
#include "Game/System/Task.h"
#include "Game/Common/AttackHitList.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;

namespace {

/* The radius of the attack sphere (name inferred). */
static const float s_radius = MetersToUnits(2.0f);

/* HeatEffect (class name from RTTI): a 0x50-byte Task subclass that sets the status bit
 * HeatBarrier, creates an attack collision sphere of radius s_radius around the player, tracks
 * recent attack hits in m_hitList (setting param.m_isCancelled when an already-tracked attack hits
 * again), and clears the status bit and releases the collision object on destruction. */
class HeatEffect : public Task {
  public:
    /* Requires player and player->m_options to be non-null; CreateSphere must return a non-null
     * object (m_collision->SetWantsHitInfo(true) dereferences it immediately without a null check).
     * When m_attack.lock() is non-null, also requires player->m_charaColli to be non-null. Binds
     * raw `this` pointers into CharaColliAttack's callbacks, so attack dispatch must stop before
     * teardown starts (resetting m_collision leaves any externally retained attack alive while
     * ~HeatEffect() destroys m_hitList and this task). */
    HeatEffect(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
    /* Requires m_player non-null (clears the status bit without a null check). Attack dispatch must
     * stop before ~HeatEffect() runs, since DestroyCollision() only releases this task's collision
     * object reference and ~HeatEffect() then destroys m_hitList accessed by OnHitBefore(). */
    virtual ~HeatEffect();

    /* Moves the collision object to the player if it and the motion exist, then steps and prunes
     * m_hitList. Requires m_player non-null. */
    virtual void Update(float /*dt*/);

  private:
    /* The attack's callback before a hit (name inferred): sets param.m_isCancelled if
     * param.m_defender is already tracked in m_hitList, then records param.m_defender. */
    void OnHitBefore(AttackCallbackParam &param);
    /* The attack's callback after a hit (name inferred); it does nothing. */
    void OnHitAfter(AttackCallbackParam &param);
    /* Creates the attacking collision object and registers callbacks (name inferred). */
    void CreateCollision();
    /* Releases m_collision if non-null (name inferred). */
    void DestroyCollision();
    /* Moves m_collision to the motion's node NODE_PLAYER if both exist (name inferred). */
    void UpdateCollisionPosition();

    /* 0x28 */ boost::shared_ptr<Player::PlayerBase> m_player;
    /* 0x30 */ boost::shared_ptr<CharaColliBase> m_collision;
    /* 0x38 */ boost::weak_ptr<CharaColliAttack> m_attack;

  public:
    /* 0x40 */ AttackHitList m_hitList;
};
CHECK_SIZEOF(HeatEffect, 0x50);
CHECK_OFFSETOF(HeatEffect, m_hitList, 0x40);

HeatEffect::HeatEffect(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player)
    : Task(parent), m_player(player), m_collision(), m_attack() {
    m_name = "HeatEffect";
    CreateCollision();
    m_player->m_status.Set(Player::PlayerStatus::HeatBarrier);
}

HeatEffect::~HeatEffect() {
    m_player->m_status.Reset(Player::PlayerStatus::HeatBarrier);
    DestroyCollision();
}

void HeatEffect::Update(float /*dt*/) {
    UpdateCollisionPosition();
    m_hitList.Decrement(1);
    m_hitList.RemoveExpired();
}

void HeatEffect::OnHitBefore(AttackCallbackParam &param) {
    if (!param.m_defender.expired()) {
        if (m_hitList.Contains(param.m_defender)) {
            param.m_isCancelled = true;
        }
        m_hitList.Add(param.m_defender);
    }
}

void HeatEffect::OnHitAfter(AttackCallbackParam & /*param*/) {}

void HeatEffect::CreateCollision() {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_collision = manager->CreateSphere(
        g_zeroVector, s_radius, 0x40000, CULLING_GROUP_PLAYER_ATTACK, 0,
        m_player->m_options->GetOption(Player::PlayerOptions::OPTION_EXTERNAL), g_zeroVector);
    m_collision->SetWantsHitInfo(true);
    m_attack = manager->CreateAttack(m_collision).lock();
    boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();
    if (attack) {
        attack->SetAttack(ATTACK_LEVEL_3, 1.0f, ATTACK_KIND_EXPLOSION,
                          boost::bind(&HeatEffect::OnHitBefore, this, _1),
                          boost::bind(&HeatEffect::OnHitAfter, this, _1));
        attack->AddHit(m_player->m_charaColli->GetAttack());
    }
}

void HeatEffect::DestroyCollision() {
    if (m_collision) {
        m_collision.reset();
    }
}

void HeatEffect::UpdateCollisionPosition() {
    Player::PlayerMotion *motion = m_player->m_motion;
    if (motion && m_collision) {
        Player::PlayerMotionNode *node = motion->GetNode(Player::PlayerMotion::NODE_PLAYER);
        m_collision->SetPosition(node->position);
    }
}

} // namespace

/* Factory for HeatEffect (name inferred; USA (GUPE8P) 0x8033FBA0). Allocates and attaches a new
 * HeatEffect task to parent via Task(parent); caller owns the task via the Task tree (returns null
 * on outer task allocation failure). When allocation succeeds, requires player and
 * player->m_options to be non-null, requires CreateSphere to return a collision object (the
 * constructor dereferences it immediately), and requires player->m_charaColli to be non-null
 * whenever m_attack.lock() succeeds. */
namespace Player {
Task *CreateBarrierHeatEffect(Task *parent, const boost::shared_ptr<PlayerBase> &player) {
    return new HeatEffect(parent, player);
}
} // namespace Player
