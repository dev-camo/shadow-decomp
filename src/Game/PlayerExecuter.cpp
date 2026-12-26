/* Player::Executer (class name from RTTI): the task that runs a player's behaviours, and
 * Player::WaitTalkingCommand, the command it sends. The file name is inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerExecuter.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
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

/* The id that ChangeBehavior passes to a new behaviour as the previous one when there is no current
 * behaviour, and that the destructor passes to the current behaviour as the next one (name
 * inferred). */
static const int kNoBehavior = 0x25;

Executer::Executer(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_player(player) {
    m_player->m_executer = this;
    field_0x48 = 10.0f;
    field_0x4C = 0;
}

Executer::~Executer() {
    if (m_behavior.get() != 0) {
        m_behavior->Finalize(kNoBehavior);
    }
    m_player->m_executer = 0;
}

void Executer::SetFactory(const boost::shared_ptr<Behavior::Factory> &factory) {
    m_factory = factory;
}

bool Executer::ChangeBehavior(const Behavior::InitializeArgs &args) {
    int previousId;
    if (m_behavior.get() != 0) {
        previousId = m_behavior->m_id;
    } else {
        previousId = kNoBehavior;
    }

    boost::shared_ptr<Behavior::Behavior> behavior = m_factory->Create(args.m_id);
    field_0x48 = 10.0f;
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

bool Executer::IsBehavior(int id) {
    if (m_behavior.get() != 0 && id == m_behavior->m_id) {
        return true;
    }
    return false;
}

/* Runs one update with the float that the player's pointer at 0x60 refers to: UpdateWaitTalking,
 * the player's UpdateInvincibleTime, UpdateGravity, the normalisation of the player's vector at
 * 0xB8 when its length is greater than 1, the current behaviour's Update, UpdateRotation, and then
 * the player's updates: its history (PlayerBase::AddHistoryRecord), its collision, which is
 * disabled while the status bit NoCollision is set and enabled otherwise, its target and its
 * options. It then clears the vectors at 0x24 and 0xB8 and the status bit HasInput, copies the
 * position to 0xD0 and calls PlayerBase::UpdateCameraAlpha. */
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

/* Handles the commands that reach the executer. For every command it handles except ids 3 and 0x17
 * it marks the command as received:
 * - 1 (AccelerateInputCommand): unless the vector's squared length compares below 1e-4 (so an
 *   unordered value also passes), sets the status bit HasInput and adds the vector to the player's
 *   vector at 0xB8.
 * - 2 (SetPositionCommand): stores the position at 0xD0, in the position and at 0xDC.
 * - 3 (SetAngleCommand): passes the player to the command's fn_801D9CFC, then sets the player's
 *   rotation to the angles (fn_8040F364) of the directions (0, 0, -1) and (0, 1, 0) turned by the
 *   product of the inverse of the matrix at 0x1E4 and the rotation by the player's angles about the
 *   y, x and z axes.
 * - 5 (SetVelocityCommand): adds the velocity to the player's vector at 0x18, then clears the
 *   status bit OnGround when that vector points along the vector at 0x1C8 (positive dot product).
 * - 0xB and 0xC: nothing else.
 * - 0x17 (SetTransparentCommand): passes the word at 0x1C and the float to
 *   PlayerBase::SetCameraAlpha.
 * - 0x18 (SetLightCommand): passes the word to fn_800AA638 of the player's motion task, when the
 *   player has one.
 * - 0x1C (ScoreCommand): adds the normal, the hero and the dark score to those of the player with
 *   the number at 0x54 (0 when it is -1), when StageStatus::GetPlayer does not return null, and the
 *   energy to the hero and the dark gauge, when StageStatus::Instance does not.
 * - 0x132 (Player::WaitTalkingCommand): calls CallMessageWaitTalking when the player's word at 0x5C
 *   is 1 and otherwise CallMessageWaitTalkingNpc with a weak pointer to the player, passing 0.005
 *   to either as the chance with which it requests message 441 instead of a randomly chosen one. */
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

/* Unless the status bit KeepUpVector is set, sets the player's vector at 0xF4 to the one at 0xE8,
 * or through fn_800932B4 when UpFollowsGround is set. It then sets the rotation at 0x10C to the one
 * that turns (0, 1, 0) onto that vector, the matrix at 0x11C to its rotation and the matrix at
 * 0x14C to that matrix's inverse, and clears the vector at 0x100. When Gravity is set, it sets that
 * vector to s times the vector at 0x1C8 (WallRun clear and the ability StickToGround set) or at
 * 0xF4, where s is -0.0625 (StandStill set), otherwise -800 (OnGround set), otherwise -320, and
 * adds it to CharInfo's vector at 0x24. */
void Executer::UpdateGravity() {
    if (!m_player->m_status.Test(PlayerStatus::KeepUpVector)) {
        if (m_player->m_status.Test(PlayerStatus::UpFollowsGround)) {
            fn_800932B4(m_player);
        } else {
            m_player->m_up = m_player->m_worldUp;
        }
    }

    m_player->m_upQuat = fn_800934FC(m_player->m_up);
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

/* Unless the status bit KeepRotation is set, turns the player's rotation towards a target by min(30
 * * dt, 1) (fn_8040F16C, order 2). The target keeps only the y angle, unless the absolute dot
 * product of the vector at 0xF4 and the direction that PlayerBase::GetForward gives for the player
 * is above 0.985: then it is the rotation (fn_8040F364) of the direction that PlayerBase::GetUp
 * gives, turned by the inverse of the matrix at 0x11C and negated unless the dot product is
 * negative, with the vector at 0xF4 as the up direction. Then, in every case, wraps the three
 * angles into the range -pi to pi (fn_8040E99C). */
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

/* While the player's word at 0x54 is not -1: unless the ability WaitTalking is set and the idle
 * time of the player's input is not 0, sets field_0x48 to 20. Otherwise it subtracts dt from
 * field_0x48, and once that is no longer positive it sends a new Player::WaitTalkingCommand,
 * increments field_0x4C and sets field_0x48 to 20. The command goes to the player, or, when the
 * selected mission of MissionManager is Dark or Hero and bit 8 of fn_8040EA90(0x7FFF) is clear, to
 * the character that NpcManager::GetNpc returns for the id from NpcManager::GetActiveCharacter when
 * that character still exists. */
void Executer::UpdateWaitTalking(float dt) {
    if (m_player->field_0x54 == -1) {
        return;
    }

    if (!m_player->m_abilities.Test(PlayerAbility::WaitTalking) ||
        m_player->GetInput()->GetIdleTime() == 0.0f) {
        field_0x48 = 20.0f;
        return;
    }

    field_0x48 -= dt;
    if (field_0x48 <= 0.0f) {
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
        field_0x4C++;
        field_0x48 = 20.0f;
    }
}

} // namespace Player
