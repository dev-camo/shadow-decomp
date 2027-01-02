/* Player::Control::Approach (class name from RTTI). The file name is inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Player/PlayerControlApproach.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerController.h"
#include "Game/Common/Target.h"
#include "Game/Math/Geometry.h"

namespace Player {
namespace Control {

const char *Approach::s_name = "Approach";

Approach::Approach(const boost::shared_ptr<PlayerBase> &player)
    : ControlBase(player, s_name, Type::Approach) {}

Approach::~Approach() {}

void Approach::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsApproach &approachArgs = dynamic_cast<const InitializeArgsApproach &>(args);
    m_action = approachArgs.m_action;
    m_target = approachArgs.m_target;

    boost::shared_ptr<Target> target = m_target.lock();
    if (target) {
        m_targetInfo = target->GetInfo();
        m_player->m_charaColli->SetTouchFilter(m_targetInfo);
    }
    m_time = 0.0f;
}

void Approach::Finalize(Type::Id) {
    m_player->m_charaColli->ClearTouchFilter();
}

/* Ends, by changing back to the control UserInput, when the target or its character info no longer
 * exists, when the status bit OnGround is clear or when m_time, after adding dt, has reached 1.
 * Otherwise it takes the vector from the player's position to the point that the target gives for
 * that position (GetClosestPoint), clears its y, normalises it (Vector3::Normalize) and sends the
 * player an AccelerateInputCommand with half of it (the command is null when its allocation fails).
 * When the dot product of the normalised vector and the player's vector from PlayerBase::GetForward
 * is at least 0.966 and the character info that the player touches
 * (PlayerCharaColli::GetTouchedCharInfo) is the target's, it sends the command of m_action, if any,
 * and ends in the same way. */
void Approach::Update(float dt) {
    if (m_target.expired() || m_targetInfo.expired() ||
        !m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_controller->ChangeControl(InitializeArgs(Type::UserInput));
        return;
    }

    m_time += dt;
    if (m_time >= 1.0f) {
        m_player->m_controller->ChangeControl(InitializeArgs(Type::UserInput));
        return;
    }

    boost::shared_ptr<Target> target = m_target.lock();
    boost::shared_ptr<CharInfo> targetInfo = m_targetInfo.lock();

    Vector3 direction = target->GetClosestPoint(&m_player->m_position) - m_player->m_position;
    direction.y = 0.0f;
    direction.Normalize();
    float dot = Dot(direction, m_player->GetForward());
    direction *= 0.5f;
    m_player->ReceiveCommand(new AccelerateInputCommand(direction, 1));

    if (dot >= 0.966f) {
        boost::shared_ptr<CharInfo> info = m_player->m_charaColli->GetTouchedCharInfo().lock();
        if (info == targetInfo) {
            switch (m_action) {
            case ApproachControlCommand::ACTION_PICKUP_OBJECT:
                m_player->ReceiveCommand(new PickupObjectCommand(m_target, 2));
                break;
            case ApproachControlCommand::ACTION_TURN_OVER:
                m_player->ReceiveCommand(new TurnOverCommand(m_target, 2));
                break;
            }
            m_player->m_controller->ChangeControl(InitializeArgs(Type::UserInput));
            return;
        }
    }
}

ControlBase *Approach::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Approach(player);
}

} // namespace Control
} // namespace Player
