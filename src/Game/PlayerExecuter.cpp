/* Player::Executer (class name from RTTI): the task that runs a player's behaviours, and
 * Player::WaitTalkingCommand, the command it sends. The file name is inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerExecuter.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerInput.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerOption.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/MissionManager.h"
#include "Game/StageStatus.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/NpcMessage.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/NpcManage.h"

namespace Player {

/* Player::WaitTalkingCommand (class name from RTTI, with CharCommand and Player::PlayerCommand as
 * its bases): the command with the id 0x132, which UpdateWaitTalking sends. It adds no members and
 * overrides no virtual function, and its destructor is the implicit one: the original's (0x800A826C
 * in USA (GUPE8P)) is at the end of this file's code. The constructor is defined in the class: its
 * only copy (0x800A7488) follows UpdateWaitTalking, its only caller. Player::Executer's command
 * handler answers the command with a call of CallMessageWaitTalking or CallMessageWaitTalkingNpc
 * (Game/NpcMessage.h). */
class WaitTalkingCommand : public PlayerCommand {
  public:
    WaitTalkingCommand() : PlayerCommand(0x132, 4) {}
};
CHECK_SIZEOF(WaitTalkingCommand, 0x14);

Executer::Executer(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_player(player) {
    m_player->m_executer = this;
    m_waitTalkingTime = 10.0f;
    m_waitTalkingCount = 0;
}

Executer::~Executer() {
    if (m_behavior.get() != 0) {
        m_behavior->Finalize(Behavior::Type::Max);
    }
    m_player->m_executer = 0;
}

void Executer::SetFactory(const boost::shared_ptr<Behavior::Factory> &factory) {
    m_factory = factory;
}

bool Executer::ChangeBehavior(const Behavior::InitializeArgs &args) {
    Behavior::Type::Id previousId;
    if (m_behavior.get() != 0) {
        previousId = m_behavior->m_id;
    } else {
        previousId = Behavior::Type::Max;
    }

    boost::shared_ptr<Behavior::Behavior> behavior = m_factory->Create(args.m_id);
    m_waitTalkingTime = 10.0f;
    if (behavior.get() != 0 && behavior->CanInitialize(previousId, args)) {
        if (m_behavior.get() != 0) {
            m_behavior->Finalize(behavior->m_id);
        }
        m_behavior = behavior;
        if (m_behavior.get() != 0) {
            m_behavior->Initialize(previousId, args);
        }
        return true;
    }
    return false;
}

bool Executer::IsBehavior(Behavior::Type::Id id) {
    if (m_behavior.get() != 0 && id == m_behavior->m_id) {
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
    float dt = *m_player->field_0x60;

    UpdateWaitTalking(dt);
    m_player->UpdateInvincibleTime(dt);
    UpdateGravity();
    if (m_player->m_inputVector.LengthSquared() > 1.0f) {
        m_player->m_inputVector.Normalize();
    }
    if (m_behavior.get() != 0) {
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

    m_player->field_0x24.Clear();
    m_player->m_inputVector.Clear();
    m_player->m_status.Reset(PlayerStatus::HasInput);
    m_player->m_previousPosition = m_player->m_position;
    m_player->UpdateCameraAlpha();
}

/* Handles the commands that the current behaviour has left:
 * - AccelerateInputCommand (1): adds its vector to the input vector and sets the status bit
 *   HasInput, unless the vector is shorter than 0.01.
 * - SetPositionCommand (2): sets the position, m_previousPosition and m_lastSetPosition.
 * - SetAngleCommand (3): lets the command set the rotation (fn_801D9CFC), then turns the rotation
 *   from the world's axes into those of m_normalMatrix.
 * - SetVelocityCommand (5): adds its velocity to the player's (0x18). When that then leads away
 *   from the ground (m_normal), resets the status bit OnGround.
 * - RideCommand (0xB) and LeaveCommand (0xC): nothing.
 * - SetTransparentCommand (0x17): sets the player's transparency for a camera
 *   (PlayerBase::SetCameraAlpha).
 * - SetLightCommand (0x18): passes the light to the motion task, when there is one.
 * - ScoreCommand (0x1C): adds the scores to the player's, and the energies to the hero and the dark
 *   gauge. A player whose number (0x54) is -1 adds to the scores of player 0.
 * - WaitTalkingCommand (0x132): CallMessageWaitTalking, or CallMessageWaitTalkingNpc for a
 *   character that is not a player (0x5C is not 1). 0.005 is the chance of message 441 (see
 *   Game/NpcMessage.h).
 *
 * All but SetAngleCommand and SetTransparentCommand are then marked as received. */
void Executer::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case 1: {
        AccelerateInputCommand *input = static_cast<AccelerateInputCommand *>(command);
        if (!(input->m_vector.x * input->m_vector.x + input->m_vector.y * input->m_vector.y +
                  input->m_vector.z * input->m_vector.z <
              1e-4f)) {
            m_player->m_status.Set(PlayerStatus::HasInput);
            Vector3 vector(input->m_vector);
            m_player->m_inputVector += vector;
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case 2: {
        SetPositionCommand *position = static_cast<SetPositionCommand *>(command);
        m_player->m_previousPosition = position->m_position;
        m_player->m_position = position->m_position;
        m_player->m_lastSetPosition = position->m_position;
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case 5:
        m_player->field_0x18 += static_cast<SetVelocityCommand *>(command)->m_velocity;
        if (Dot(m_player->field_0x18, m_player->m_normal) > 0.0f) {
            m_player->m_status.Reset(PlayerStatus::OnGround);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 3: {
        command->fn_801D9CFC(m_player);
        Matrix34 matrix = lbl_805E0720;
        matrix.RotateY(m_player->m_rotation.y);
        matrix.RotateX(m_player->m_rotation.x);
        matrix.RotateZ(m_player->m_rotation.z);
        matrix = m_player->m_normalMatrix.Inverse() * matrix;
        Vector3 forward;
        Vector3 up;
        forward = matrix * Vector3(0.0f, 0.0f, -1.0f);
        up = matrix * Vector3(0.0f, 1.0f, 0.0f);
        m_player->m_rotation = fn_8040F364(forward, up);
        break;
    }
    case 0xB:
    case 0xC:
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x17: {
        SetTransparentCommand *transparent = static_cast<SetTransparentCommand *>(command);
        m_player->SetCameraAlpha(transparent->field_0x1C, transparent->m_alpha);
        break;
    }
    case 0x18:
        if (m_player->m_motion != 0) {
            m_player->m_motion->fn_800AA638(static_cast<SetLightCommand *>(command)->field_0x14);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x1C: {
        ScoreCommand *score = static_cast<ScoreCommand *>(command);
        int index = m_player->field_0x54;
        if (index == -1) {
            index = 0;
        }
        PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(index);
        if (playerStatus != 0) {
            playerStatus->m_scores.Add(ScoreCounters::NORMAL, score->m_normalScore);
            playerStatus->m_scores.Add(ScoreCounters::HERO, score->m_heroScore);
            playerStatus->m_scores.Add(ScoreCounters::DARK, score->m_darkScore);
        }
        StageStatus *stageStatus = StageStatus::Instance();
        if (stageStatus != 0) {
            stageStatus->m_gauges.Add(HeroDarkGauges::HERO, score->m_heroGauge);
            stageStatus->m_gauges.Add(HeroDarkGauges::DARK, score->m_darkGauge);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case 0x132:
        if (m_player->field_0x5C == 1) {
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
        m_player->field_0x24 += m_player->m_gravity;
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
        UnkRotation3 target;
        const Vector3 &direction = m_player->GetForward();
        float dot = Dot(m_player->m_up, direction);
        if (fn_8000A980(dot) > 0.985f) {
            Matrix34 inverse = m_player->m_upMatrix.Inverse();
            Vector3 up(m_player->m_up);
            Vector3 forward = inverse * m_player->GetUp() * (dot < 0.0f ? 1.0f : -1.0f);
            target = fn_8040F364(forward, up);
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
        m_player->m_rotation = fn_8040F16C(&m_player->m_rotation, &target, 2, t);
    }

    m_player->m_rotation.x = fn_8040E99C(m_player->m_rotation.x);
    m_player->m_rotation.y = fn_8040E99C(m_player->m_rotation.y);
    m_player->m_rotation.z = fn_8040E99C(m_player->m_rotation.z);
}

/* Sends a WaitTalkingCommand when m_waitTalkingTime is over. The time runs only while the player
 * has the ability WaitTalking and gets no input; otherwise it starts again at 20. A player whose
 * number (0x54) is -1 does not talk.
 *
 * The command goes to the player itself. On the Dark and the Hero mission it goes, in half of the
 * cases, to the NPC that accompanies the player, when there is one. */
void Executer::UpdateWaitTalking(float dt) {
    if (m_player->field_0x54 == -1) {
        return;
    }

    if (!m_player->m_abilities.Test(PlayerAbility::WaitTalking) ||
        m_player->GetInput()->GetIdleTime() == 0.0f) {
        m_waitTalkingTime = 20.0f;
        return;
    }

    m_waitTalkingTime -= dt;
    if (m_waitTalkingTime <= 0.0f) {
        MissionType selected = MissionManager::Instance()->m_selected;
        boost::shared_ptr<CharInfo> receiver(m_player);
        switch (selected) {
        case MISSION_DARK:
        case MISSION_HERO:
            if (!(fn_8040EA90(0x7FFF) & 0x100)) {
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

} // namespace Player
