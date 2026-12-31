/* Player::Executer (class name from RTTI): the task that runs a player's behaviours, and
 * Player::WaitTalkingCommand, the command it sends. The file name is inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Player/PlayerExecuter.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerInput.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerOption.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Gadget/Common/NpcMessage.h"
#include "Game/Math/Random.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/Npc/NpcManage.h"
#include <cmath>

namespace Player {

/* Player::WaitTalkingCommand (class name from RTTI, with CharCommand and Player::PlayerCommand as
 * its bases): the command that UpdateWaitTalking sends. It adds no members and overrides no virtual
 * function, and its destructor is the implicit one: the original's (0x800A826C in USA (GUPE8P)) is
 * at the end of this file's code. The constructor is defined in the class: its only copy
 * (0x800A7488) follows UpdateWaitTalking, its only caller. Player::Executer's command handler
 * answers the command with a call of CallMessageWaitTalking or CallMessageWaitTalkingNpc
 * (NpcMessage.h). */
class WaitTalkingCommand : public PlayerCommand {
  public:
    WaitTalkingCommand() : PlayerCommand(TYPE_WAIT_TALKING, 4) {}
};
CHECK_SIZEOF(WaitTalkingCommand, 0x14);

Executer::Executer(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_player(player) {
    m_player->m_executer = this;
    m_waitTalkingTime = 10.0f;
    m_waitTalkingCount = 0;
}

Executer::~Executer() {
    if (m_behavior) {
        m_behavior->Finalize(Behavior::Type::Max);
    }
    m_player->m_executer = 0;
}

void Executer::SetFactory(const boost::shared_ptr<Behavior::Factory> &factory) {
    m_factory = factory;
}

bool Executer::ChangeBehavior(const Behavior::InitializeArgs &args) {
    Behavior::Type::Id previousId;
    if (m_behavior) {
        previousId = m_behavior->m_id;
    } else {
        previousId = Behavior::Type::Max;
    }

    boost::shared_ptr<Behavior::Behavior> behavior = m_factory->Create(args.m_id);
    m_waitTalkingTime = 10.0f;
    if (behavior && behavior->CanInitialize(previousId, args)) {
        if (m_behavior) {
            m_behavior->Finalize(behavior->m_id);
        }
        m_behavior = behavior;
        if (m_behavior) {
            m_behavior->Initialize(previousId, args);
        }
        return true;
    }
    return false;
}

bool Executer::IsBehavior(Behavior::Type::Id id) {
    if (m_behavior && id == m_behavior->m_id) {
        return true;
    }
    return false;
}

/* Runs one frame of the player, in this order: the time until it talks, the time of its
 * invincibility, its up vector and gravity, the current behaviour, its rotation, history,
 * collision, target and options. The input vector is cut to the length 1 before the behaviour gets
 * it. The behaviour is held by a second pointer during its Update, because it can change the
 * player's behaviour. The collision is off while the status bit NoCollision is set.
 *
 * What is collected anew in each frame is cleared at the end: the acceleration (0x24), the input
 * vector and the status bit HasInput. */
void Executer::UpdatePlayer() {
    float dt = m_player->GetFrameTime()->time;

    UpdateWaitTalking(dt);
    m_player->UpdateInvincibleTime(dt);
    UpdateGravity();
    if (m_player->m_inputVector.LengthSquared() > 1.0f) {
        m_player->m_inputVector.Normalize();
    }
    if (m_behavior) {
        boost::shared_ptr<Behavior::Behavior> behavior = m_behavior;
        behavior->Update(dt);
    }
    UpdateRotation(dt);

    m_player->AddHistoryRecord();
    if (m_player->m_status.Test(PlayerStatus::NoCollision)) {
        m_player->m_charaColli->Disable();
    } else {
        m_player->m_charaColli->Enable();
    }
    m_player->m_charaColli->Update();
    m_player->m_target->Update();
    m_player->m_options->Update();

    m_player->m_acceleration.Clear();
    m_player->m_inputVector.Clear();
    m_player->m_status.Reset(PlayerStatus::HasInput);
    m_player->m_previousPosition = m_player->m_position;
    m_player->UpdateCameraAlpha();
}

/* Handles the commands that the current behaviour has left:
 * - AccelerateInputCommand: adds its direction to the input vector and sets the status bit
 *   HasInput, unless it is shorter than 0.01.
 * - SetPositionCommand: sets the position, m_previousPosition and m_lastSetPosition.
 * - SetAngleCommand: lets the command set the rotation (Execute), then turns the rotation from the
 *   world's axes into those of m_normalMatrix.
 * - SetVelocityCommand: adds its velocity to the player's. When that then leads away from the
 *   ground (m_normal), resets the status bit OnGround.
 * - RideCommand and LeaveCommand: nothing.
 * - SetTransparentCommand: sets the player's transparency for a camera
 *   (PlayerBase::SetCameraAlpha).
 * - SetLightCommand: passes the light to the motion task, when there is one.
 * - ScoreCommand: adds the scores to the player's, and the energies to the hero and the dark gauge.
 *   A player whose m_userID is -1 adds to the scores of player 0.
 * - WaitTalkingCommand: CallMessageWaitTalking, or CallMessageWaitTalkingNpc for a character that
 *   is not a player (by its category). 0.005 is the chance of message 441 (see NpcMessage.h).
 *
 * All but SetAngleCommand and SetTransparentCommand are then marked as received. */
void Executer::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case CharCommand::TYPE_ACCELERATE_INPUT: {
        AccelerateInputCommand *input = static_cast<AccelerateInputCommand *>(command);
        if (!IsNearZero(input->m_input)) {
            m_player->m_status.Set(PlayerStatus::HasInput);
            Vector3 vector(input->m_input);
            m_player->m_inputVector += vector;
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case CharCommand::TYPE_SET_POSITION: {
        SetPositionCommand *position = static_cast<SetPositionCommand *>(command);
        m_player->m_previousPosition = position->m_position;
        m_player->m_position = position->m_position;
        m_player->m_lastSetPosition = position->m_position;
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case CharCommand::TYPE_SET_VELOCITY:
        m_player->m_velocity += static_cast<SetVelocityCommand *>(command)->m_velocity;
        if (Dot(m_player->m_velocity, m_player->m_normal) > 0.0f) {
            m_player->m_status.Reset(PlayerStatus::OnGround);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_SET_ANGLE: {
        command->Execute(m_player);
        Vector3 forward;
        Vector3 up;
        Matrix34 matrix = g_identityMatrix;
        matrix.RotateY(m_player->m_rotation.y);
        matrix.RotateX(m_player->m_rotation.x);
        matrix.RotateZ(m_player->m_rotation.z);
        matrix = m_player->m_normalMatrix.Inverse() * matrix;
        forward = matrix.TransformPoint(Vector3(0.0f, 0.0f, -1.0f));
        up = matrix.TransformPoint(Vector3(0.0f, 1.0f, 0.0f));
        m_player->m_rotation = ForwardUpToRotationZXY(forward, up);
        break;
    }
    case CharCommand::TYPE_RIDE:
    case CharCommand::TYPE_LEAVE:
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_SET_TRANSPARENT: {
        SetTransparentCommand *transparent = static_cast<SetTransparentCommand *>(command);
        m_player->SetCameraAlpha(transparent->m_cameraIndex, transparent->m_alpha);
        break;
    }
    case CharCommand::TYPE_SET_LIGHT:
        if (m_player->m_motion) {
            m_player->m_motion->SetLight(static_cast<SetLightCommand *>(command)->m_lightNum);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_SCORE: {
        ScoreCommand *score = static_cast<ScoreCommand *>(command);
        int index = m_player->m_userID;
        if (index == -1) {
            index = 0;
        }
        PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(index);
        if (playerStatus) {
            playerStatus->m_scores.Add(ScoreCounters::NORMAL, score->m_normalScore);
            playerStatus->m_scores.Add(ScoreCounters::HERO, score->m_heroScore);
            playerStatus->m_scores.Add(ScoreCounters::DARK, score->m_darkScore);
        }
        StageStatus *stageStatus = StageStatus::Instance();
        if (stageStatus) {
            stageStatus->m_gauges.Add(HeroDarkGauges::HERO, score->m_heroGauge);
            stageStatus->m_gauges.Add(HeroDarkGauges::DARK, score->m_darkGauge);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case PlayerCommand::TYPE_WAIT_TALKING:
        if (m_player->GetCategory() == CharInfo::CATEGORY_PLAYER) {
            CallMessageWaitTalking(0.005f);
        } else {
            CallMessageWaitTalkingNpc(m_player, 0.005f);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

/* Updates the player's up vector and what follows from it (m_upQuat, m_upMatrix,
 * m_inverseUpMatrix), then the gravity, and adds the gravity to the acceleration (0x24).
 *
 * The up vector stays as it is while the status bit KeepUpVector is set. With UpFollowsGround it
 * follows the ground (UpdateUpVector), otherwise it is m_worldUp.
 *
 * There is gravity only while the status bit Gravity is set: 320 in the air, 800 on the ground, and
 * next to none while the player stands still (StandStill). It points against the up vector or, with
 * the ability StickToGround and without WallRun, against the ground's normal. */
void Executer::UpdateGravity() {
    if (!m_player->m_status.Test(PlayerStatus::KeepUpVector)) {
        if (m_player->m_status.Test(PlayerStatus::UpFollowsGround)) {
            UpdateUpVector(m_player);
        } else {
            m_player->m_up = m_player->m_worldUp;
        }
    }

    m_player->m_upQuat = UpToQuaternion(m_player->m_up);
    m_player->m_upMatrix = Matrix34::Rotation(m_player->m_upQuat);
    m_player->m_inverseUpMatrix = m_player->m_upMatrix.Inverse();
    m_player->m_gravity.Clear();

    if (m_player->m_status.Test(PlayerStatus::Gravity)) {
        float scale;
        if (m_player->m_status.Test(PlayerStatus::StandStill)) {
            scale = -0.0625f;
        } else if (m_player->m_status.Test(PlayerStatus::OnGround)) {
            scale = -800.0f;
        } else {
            scale = -320.0f;
        }
        if (!m_player->m_status.Test(PlayerStatus::WallRun) &&
            m_player->m_abilities.Test(PlayerAbility::StickToGround)) {
            m_player->m_gravity = m_player->m_normal * scale;
        } else {
            m_player->m_gravity = m_player->m_up * scale;
        }
        m_player->m_acceleration += m_player->m_gravity;
    }
}

/* Turns the player upright, unless the status bit KeepRotation is set: 30 * dt of the way, at most
 * all of it, to a rotation about the y axis alone. The player keeps the direction in which it
 * faces. When it faces almost straight up or down (the cosine to the up vector is above 0.985 or
 * below -0.985), its y angle does not tell that direction: then the target faces where the top of
 * the player's head points when it looks down, and the other way when it looks up. At the end the
 * three angles are brought into the range from -pi to pi, also with KeepRotation. */
void Executer::UpdateRotation(float dt) {
    if (!m_player->m_status.Test(PlayerStatus::KeepRotation)) {
        Angle3 target;
        float dot = Dot(m_player->m_up, m_player->GetForward());
        if (std::fabs(dot) > 0.985f) {
            Matrix34 inverse = m_player->m_upMatrix.Inverse();
            Vector3 up(m_player->m_up);
            Vector3 forward = inverse * m_player->GetUp() * (dot < 0.0f ? 1.0f : -1.0f);
            target = ForwardUpToRotationZXY(forward, up);
        } else {
            target.x = 0.0f;
            target.y = m_player->m_rotation.y;
            target.z = 0.0f;
        }

        float rate = 30.0f * dt;
        float t = 1.0f;
        if (rate < t) {
            t = rate;
        }
        m_player->m_rotation = SlerpRotation(&m_player->m_rotation, &target, ROTATE_ORDER_ZXY, t);
    }

    m_player->m_rotation.x = NormalizeAngle(m_player->m_rotation.x);
    m_player->m_rotation.y = NormalizeAngle(m_player->m_rotation.y);
    m_player->m_rotation.z = NormalizeAngle(m_player->m_rotation.z);
}

/* Sends a WaitTalkingCommand when m_waitTalkingTime is over. The time runs only while the player
 * has the ability WaitTalking and gets no input; otherwise it starts again at 20. A player whose
 * m_userID is -1 does not talk.
 *
 * The command goes to the player itself. On the Dark and the Hero mission it goes, in half of the
 * cases, to the NPC that accompanies the player, when there is one. */
void Executer::UpdateWaitTalking(float dt) {
    if (m_player->GetUserID() == -1) {
        return;
    }

    if (!m_player->m_abilities.Test(PlayerAbility::WaitTalking) ||
        m_player->GetInput()->GetIdleTime() == 0.0f) {
        m_waitTalkingTime = 20.0f;
    } else {
        m_waitTalkingTime -= dt;
        if (m_waitTalkingTime <= 0.0f) {
            Mission::Type::Id selected = MissionManager::Instance()->m_selected;
            boost::shared_ptr<CharInfo> receiver(m_player);
            switch (selected) {
            case Mission::Type::Dark:
            case Mission::Type::Hero:
                if (!(RandomInt(0x7FFF) & 0x100)) {
                    NpcManager *manager = NpcManager::Instance();
                    boost::weak_ptr<CharInfo> character =
                        manager->GetNpc(manager->GetActiveCharacter());
                    if (!character.expired()) {
                        receiver = character.lock();
                    }
                }
                break;
            }
            receiver->ReceiveCommand(new WaitTalkingCommand());
            m_waitTalkingCount++;
            m_waitTalkingTime = 20.0f;
        }
    }
}

} // namespace Player
