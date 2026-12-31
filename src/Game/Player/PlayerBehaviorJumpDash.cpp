/* Player::Behavior::JumpDash (class name from RTTI): the player dashes in the air. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerBehaviorJumpDash.h"
#include "Game/Collision/CollisionResult.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerAttack.h"
#include "Game/Player/PlayerBehaviorWallHang.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/SoundBase.h"
#include "Game/Common/CharacterTable.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

static const char *s_name = "JumpDash";

JumpDash::JumpDash(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::JumpDash) {}

JumpDash::~JumpDash() {}

bool JumpDash::CanInitialize(Type::Id, const InitializeArgs &) {
    if (m_player->m_abilities.Test(PlayerAbility::HomingAttack)) {
        return g_characterTable[m_player->GetCharacter()].hasJumpDash;
    }
    return false;
}

void JumpDash::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::JumpDash);
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPathUntilLeft);
    if (m_player->m_status.Test(PlayerStatus::SuperFlight)) {
        m_player->m_abilities.Set(PlayerAbility::UseWeapon);
        m_player->m_motion->SetMotion(PlayerMotion::STATE_SUPER_JUMP_DASH, 5.0f);
        if (m_player->m_status.Test(PlayerStatus::HasInput)) {
            TurnToMoveDirection(m_player, 1.0f);
        }
    } else {
        m_player->m_status.Set(PlayerStatus::Gravity);
        m_player->m_motion->SetMotion(PlayerMotion::STATE_JUMP_DASH, 5.0f);
        m_player->m_collisionEventHandler = boost::bind(&JumpDash::OnCollision, this, _1);
    }
    m_mode = MODE_START;
    m_player->m_sound->PlaySound(4);
    m_player->m_effect->StartBelt(5.0f);
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    m_player->m_attack->Start(Attack::KIND_DASH);
}

void JumpDash::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::JumpDash);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_collisionEventHandler.Clear();
    m_player->m_effect->StopBelt();
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    m_player->m_attack->End();
}

void JumpDash::Update(float dt) {
    Vector3 forward(m_player->GetForward());
    switch (m_mode) {
    case MODE_START:
        m_timer = 0.4f;
        m_accelTimer = 2.0f;
        m_player->m_velocity += forward * 180.0f;
        m_mode++;
        /* fall through */
    case MODE_ACCELERATE:
        m_accelTimer -= dt;
        if (m_accelTimer < 0.0f) {
            m_mode++;
        } else {
            m_player->m_acceleration += forward * 430.0f;
        }
        break;
    case MODE_GLIDE:
        break;
    }
    m_player->m_acceleration += m_player->m_inputVector * 220.0f;
    m_player->UpdatePosition();
    TurnToMoveDirection(m_player, 6.5f * dt);
    MoveWithCollision(m_player, 0);
    m_timer -= dt;
    if (m_timer <= 0.0f) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
    }
    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Landing));
    }
}

void JumpDash::OnCollision(CollisionEventArgs &event) {
    SonicteamUSA::System::Collision::CollisionResult *result = event.result;
    u32 attr = result->GetRangeAttr();
    if ((attr & g_noWallHangAttribute) == 0 && (attr & g_wallHangAttribute) != 0) {
        Vector3 normal(result->GetDetail()->GetFaceNormal());
        if (m_player->m_executer->ChangeBehavior(InitializeArgsWallHang(normal, event.charInfo))) {
            return;
        }
    }
    m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
}

Behavior *JumpDash::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new JumpDash(player);
}

void JumpDash::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_jumpDashBehaviorDesc = {JumpDash::Create, JumpDash::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
