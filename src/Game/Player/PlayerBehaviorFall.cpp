/* Player::Behavior::Fall (class name from RTTI): the player falls. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Player/PlayerBehaviorFall.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Player/GroundRecord.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerAttack.h"
#include "Game/Player/PlayerBehaviorEdgeHang.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerKind.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Fall";

/* How far above the player and how far in front of it an edge to hang on may be (names
 * inferred). */
static const float s_edgeSearchOffsetY = MetersToUnits(0.6f);
static const float s_edgeSearchOffsetX = MetersToUnits(0.3f);

Fall::Fall(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, Type::Fall) {}

Fall::~Fall() {}

bool Fall::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Fall::Initialize(Type::Id previousId, const InitializeArgs &) {
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_abilities.Set(PlayerAbility::LightDash);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_timer = 0.5f;
    switch (previousId) {
    case Type::HomingJump:
        m_player->m_abilities.Set(PlayerAbility::HomingAttack);
        m_player->m_abilities.Set(PlayerAbility::Attack);
        StartAttack();
        break;
    case Type::Jump:
        m_player->m_abilities.Set(PlayerAbility::Attack);
        m_timer = 0.0f;
        if (!m_player->m_status.Test(PlayerStatus::HoldObject)) {
            m_player->m_abilities.Set(PlayerAbility::HomingAttack);
            StartAttack();
        }
        break;
    case Type::JumpDash:
        m_timer = 0.0f;
        StartAttack();
        break;
    case Type::ChaosControl:
        m_blockCheck = TBlockManage::CreateBlockCheck(&m_player->m_position);
        break;
    }
    if (previousId != Type::HomingJump) {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_FALL, 10.0f);
    }
}

void Fall::Finalize(Type::Id) {
    StopAttack();
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_abilities.Reset(PlayerAbility::LightDash);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_abilities.Reset(PlayerAbility::HomingAttack);
}

void Fall::OnCommand(CharCommand *) {}

void Fall::Update(float dt) {
    m_player->m_acceleration += m_player->m_inputVector * 220.0f;
    if (m_blockCheck && TBlockManage::IsCheckLoading(m_blockCheck)) {
        /* The player stays in place while the stage's blocks around it load. */
    } else {
        m_blockCheck.reset();
        m_player->UpdatePosition();
        if (m_player->m_status.Test(PlayerStatus::HasInput) &&
            !m_player->m_status.Test(PlayerStatus::ParallelMove)) {
            TurnToMoveDirection(m_player, 15.0f * dt);
        }
    }
    MoveWithCollision(m_player, 0);
    UpdateEffectMatrix();

    m_timer -= dt;
    if (m_timer <= 0.0f) {
        m_timer = 0.0f;
        Vector3 edgePosition;
        Vector3 wallNormal;
        boost::weak_ptr<CharInfo> target;
        Vector2 offsets(s_edgeSearchOffsetX, s_edgeSearchOffsetY);
        if (FindHangEdge(&edgePosition, &wallNormal, &target, m_player, offsets)) {
            m_player->m_executer->ChangeBehavior(
                InitializeArgsEdgeHang(edgePosition, wallNormal, target));
            return;
        }
    }

    if (!m_effect.expired()) {
        if (m_player->IsHidden()) {
            m_effect.lock()->Hide();
        } else {
            m_effect.lock()->Show();
        }
    }

    GroundRecord *record = m_player->m_ground;
    if (record->isFound && (record->attribute & 1) &&
        Dot(record->normal, m_player->m_velocity) < 0.0f &&
        record->distance < GetLandingDistance(m_player)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Landing));
        return;
    }
    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Landing));
    }
}

void Fall::UpdateEffectMatrix() {
    PlayerMotionNode *node = m_player->m_motion->GetNode(PlayerMotion::NODE_EFFECT);
    m_effectMatrix = *node->matrix *
                     Matrix34::Translation(Vector3(0.0f, -m_player->GetRadius(), 0.0f)) *
                     Matrix34::RotationX(ToRadians(-90.0f));
}

void Fall::StartAttack() {
    if (!g_characterTable[m_player->GetCharacter()].attacksWhileFalling) {
        return;
    }

    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    m_player->m_attack->Start(Attack::KIND_JUMP);
    m_effect = m_player->m_effect->LaunchEffectFollowingMatrix(
        &m_effectMatrix, g_characterTable[m_player->GetCharacter()].beltEffectId);
    UpdateEffectMatrix();
}

void Fall::StopAttack() {
    if (!g_characterTable[m_player->GetCharacter()].attacksWhileFalling) {
        return;
    }

    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    m_player->m_attack->End();
    if (!m_effect.expired()) {
        m_effect.lock()->Deactivate();
        m_effect.reset();
    }
}

Behavior *Fall::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Fall(player);
}

void Fall::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_fallBehaviorDesc = {Fall::Create, Fall::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
