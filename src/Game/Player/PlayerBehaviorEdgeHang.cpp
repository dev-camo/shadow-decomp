/* Player::Behavior::EdgeHang (class name from RTTI): the player hangs on an edge and climbs up or
 * lets go. File name inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorEdgeHang.h"
#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliMoveArgs.h"
#include "Game/Player/GroundRecord.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Player/SoundBase.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Collision/CharaColliMoveRecord.h"
#include "boost/bind.hpp"

using Sonicteam::System::Geometry::Line;

namespace {

/* The place of the player relative to the edge, up and away from the wall (names inferred). */
const float s_hangUpOffset = MetersToUnits(-0.64f);
const float s_hangNormalOffset = MetersToUnits(0.025f);
/* Added to the player's radius to give the length of the wall probe (name inferred). */
const float s_probeExtraDist = MetersToUnits(0.4f);

} // namespace

namespace Player {
namespace Behavior {

static const char *s_name = "EdgeHang";

EdgeHang::EdgeHang(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::EdgeHang) {}

EdgeHang::~EdgeHang() {}

void EdgeHang::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case PlayerCommand::TYPE_START_JUMP:
        m_action = ACTION_CLIMB;
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_START_ACTION:
        m_action = ACTION_LET_GO;
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

bool EdgeHang::CanInitialize(Type::Id, const InitializeArgs &) {
    if (m_player->m_status.Test(PlayerStatus::HoldObject)) {
        return false;
    }
    if (m_player->m_ground->isFound != 0 && m_player->m_ground->distance < 20.0f) {
        return false;
    }
    return true;
}

void EdgeHang::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsEdgeHang *edgeArgs = dynamic_cast<const InitializeArgsEdgeHang *>(&args);
    m_player->m_status.Set(PlayerStatus::Hang);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_velocity.Clear();
    m_player->m_motion->SetMotion(PlayerMotion::STATE_EDGE_HANG, 0.0f);
    m_mode = MODE_HANG;
    m_step = 0;
    m_action = ACTION_NONE;
    m_restTime = 0.8f;
    m_edgePos = edgeArgs->m_position;
    m_edgeNormal = edgeArgs->m_normal;
    m_edgeInfo = edgeArgs->m_charInfo;
    {
        CharaColliMoveRecord record;
        record.Set(m_edgeInfo);
        m_player->SetMoveCallback(boost::bind(&EdgeHang::OnCharaColliMove, this, _1));
        m_player->SetMoveRecord(record);
        m_player->m_status.Set(PlayerStatus::OwnMoveRecord);
    }
    m_player->m_sound->PlaySound(0x12);
    Vibration::Start(10, m_player->GetUserID());
}

void EdgeHang::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::Hang);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_status.Reset(PlayerStatus::OwnMoveRecord);
    m_player->ResetMoveCallback();
    m_player->ClearMoveRecord();
}

void EdgeHang::Update(float dt) {
    switch (m_mode) {
    case MODE_HANG:
        UpdateHang(dt);
        break;
    case MODE_CLIMB:
        UpdateClimb(dt);
        break;
    }
}

void EdgeHang::PrintDebug() {}

void EdgeHang::UpdateHang(float dt) {
    switch (m_step) {
    case 0:
        m_restTime -= dt;
        if (m_restTime < 0.0f) {
            m_step++;
        }
        break;
    case 1:
        if (m_player->m_status.Test(PlayerStatus::HasInput)) {
            switch (GetRelativeDirection(m_player, m_player->m_inputVector)) {
            case DIRECTION_FRONT:
                m_action = ACTION_CLIMB;
                break;
            case DIRECTION_BACK:
                m_action = ACTION_LET_GO;
                break;
            }
        }
        break;
    }
    if (!IsWallInFront()) {
        m_action = ACTION_LET_GO;
    }
    switch (m_action) {
    case ACTION_CLIMB:
        m_mode = MODE_CLIMB;
        m_step = 0;
        break;
    case ACTION_LET_GO:
        m_player->m_velocity = -m_player->GetForward() * 50.0f;
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        break;
    }
    MoveToHangPosition(dt);
    m_player->UpdatePosition();
}

void EdgeHang::UpdateClimb(float dt) {
    switch (m_step) {
    case 0:
        m_player->m_status.Reset(PlayerStatus::OwnMoveRecord);
        m_player->ResetMoveCallback();
        m_player->ClearMoveRecord();
        m_player->m_velocity += m_player->m_up * 140.0f;
        m_player->m_status.Set(PlayerStatus::Gravity);
        m_player->m_motion->SetMotion(PlayerMotion::STATE_SPIN, 15.0f);
        m_passedUpTime = 0.0f;
        m_step++;
        break;
    case 1:
        if (IsPlayerFalling(m_player)) {
            m_step++;
        }
        break;
    case 2:
        m_player->m_acceleration += m_player->GetForward() * 220.0f;
        break;
    }
    m_player->UpdatePosition();
    if (m_step >= 2) {
        MoveWithCollision(m_player, 0);
    }
    m_passedUpTime += dt;
    if (m_passedUpTime > 1.0f) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Landing));
    }
}

void EdgeHang::OnCharaColliMove(CharaColliMoveArgs &args) {
    Matrix34 mat(Matrix34::Translation(args.m_currentPose.m_position));
    mat = GetRotatedMatrix(mat, &args.m_currentPose.m_rotation, args.m_currentPose.m_rotateOrder);
    mat = GetInverseRotatedMatrix(&mat, &args.m_prevPose.m_rotation, args.m_prevPose.m_rotateOrder);
    mat.Translate(-args.m_prevPose.m_position);
    m_edgePos = mat * m_edgePos;
    m_edgeNormal = mat.TransformDirection(m_edgeNormal);
    args.m_owner->m_position = mat * args.m_owner->m_position;
}

void EdgeHang::MoveToHangPosition(float dt) {
    Vector3 targetPos;
    targetPos = (m_edgePos + m_player->m_up * s_hangUpOffset) + m_edgeNormal * s_hangNormalOffset;
    float t = 15.0f * dt;
    float blend = t < 1.0f ? t : 1.0f;
    m_player->m_position += (targetPos - m_player->m_position) * blend;
    TurnToDirection(m_player, -m_edgeNormal, 6.5f * dt);
}

bool EdgeHang::IsWallInFront() {
    Line seg;
    seg.start = m_player->m_position;
    seg.end =
        m_player->m_position + m_player->GetForward() * (s_probeExtraDist + m_player->GetRadius());
    return !(GetHitDistance(m_player, seg, 0, 0x1A93, 0x40000, CULLING_GROUP_PLAYER) < 0.0f);
}

Behavior *EdgeHang::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new EdgeHang(player);
}

void EdgeHang::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_edgeHangBehaviorDesc = {EdgeHang::Create, EdgeHang::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
