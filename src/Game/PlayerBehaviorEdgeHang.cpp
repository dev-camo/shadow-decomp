/* Player::Behavior::EdgeHang (class name from RTTI): player edge-hang and ledge-climb behaviour.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/PlayerBehaviorEdgeHang.h"
#include "Game/CharCommand.h"
#include "Game/CharaColliMoveArgs.h"
#include "Game/GroundRecord.h"
#include "Game/MetersToUnits.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerUtility.h"
#include "Game/SoundBase.h"
#include "Game/fn_80169BB0.h"
#include "Game/CharaColliMoveRecord.h"
#include "Game/fn_8004962C.h"
#include "boost/bind.hpp"

using Sonicteam::System::Geometry::Line;

namespace {

/* Hang offsets (names inferred). */
const float s_hangUpOffset = MetersToUnits(-0.64f);
const float s_hangNormalOffset = MetersToUnits(0.025f);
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
    case 0x104:
        m_action = 1;
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x105:
        break;
    case 0x106:
        m_action = 2;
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
    m_player->field_0x18.Clear();
    m_player->m_motion->SetMotion(PlayerMotion::STATE_EDGE_HANG, 0.0f);
    m_state = 0;
    m_subState = 0;
    m_action = 0;
    m_lockTimer = 0.8f;
    m_edgePos = edgeArgs->field_0x8;
    m_edgeNormal = edgeArgs->field_0x14;
    m_edgeInfo = edgeArgs->field_0x20;
    {
        CharaColliMoveRecord record;
        record.Set(m_edgeInfo);
        m_player->SetMoveCallback(boost::bind(&EdgeHang::fn_8007F228, this, _1));
        m_player->SetMoveRecord(record);
        m_player->m_status.Set(PlayerStatus::OwnMoveRecord);
    }
    m_player->m_sound->PlaySound(0x12);
    fn_8034DF48(10, m_player->field_0x54);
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
    switch (m_state) {
    case 0:
        fn_8007F52C(dt);
        break;
    case 1:
        fn_8007F318(dt);
        break;
    }
}

void EdgeHang::PrintDebug() {}

void EdgeHang::fn_8007F52C(float dt) {
    switch (m_subState) {
    case 0:
        m_lockTimer -= dt;
        if (m_lockTimer < 0.0f) {
            m_subState++;
        }
        break;
    case 1:
        if (m_player->m_status.Test(PlayerStatus::HasInput)) {
            switch (GetRelativeDirection(m_player, m_player->m_inputVector)) {
            case DIRECTION_FRONT:
                m_action = 1;
                break;
            case DIRECTION_BACK:
                m_action = 2;
                break;
            }
        }
        break;
    }
    if (!fn_8007F058()) {
        m_action = 2;
    }
    switch (m_action) {
    case 1:
        m_state = 1;
        m_subState = 0;
        break;
    case 2:
        m_player->field_0x18 = -m_player->GetForward() * 50.0f;
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        break;
    }
    fn_8007F11C(dt);
    m_player->UpdatePosition();
}

void EdgeHang::fn_8007F318(float dt) {
    switch (m_subState) {
    case 0:
        m_player->m_status.Reset(PlayerStatus::OwnMoveRecord);
        m_player->ResetMoveCallback();
        m_player->ClearMoveRecord();
        m_player->field_0x18 += m_player->m_up * 140.0f;
        m_player->m_status.Set(PlayerStatus::Gravity);
        m_player->m_motion->SetMotion(PlayerMotion::STATE_SPIN, 15.0f);
        m_climbTimer = 0.0f;
        m_subState++;
        break;
    case 1:
        if (IsPlayerFalling(m_player)) {
            m_subState++;
        }
        break;
    case 2:
        /* Matching workaround: call operator->() explicitly so MWCC emits the same out-of-line
         * shared_ptr<PlayerBase>::operator->() call as the original (USA (GUPE8P) 0x8007F41C);
         * m_player.get() emits a separate weak get() copy that shifts the unit by 8 bytes. */
        m_player->field_0x24 += m_player->GetForward() * 220.0f;
        break;
    }
    m_player->UpdatePosition();
    if (m_subState >= 2) {
        MoveWithCollision(m_player, 0);
    }
    m_climbTimer += dt;
    if (m_climbTimer > 1.0f) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Landing));
    }
}

void EdgeHang::fn_8007F228(CharaColliMoveArgs &args) {
    Matrix34 mat(Matrix34::Translation(args.m_currentPose.m_position));
    mat = fn_8040FFBC(mat, &args.m_currentPose.m_rotation, args.m_currentPose.m_rotateOrder);
    mat = fn_8040FEBC(&mat, &args.m_prevPose.m_rotation, args.m_prevPose.m_rotateOrder);
    mat.Translate(-args.m_prevPose.m_position);
    m_edgePos = mat * m_edgePos;
    m_edgeNormal = mat.TransformDirection(m_edgeNormal);
    args.m_owner->m_position = mat * args.m_owner->m_position;
}

void EdgeHang::fn_8007F11C(float dt) {
    Vector3 targetPos;
    targetPos = (m_edgePos + m_player->m_up * s_hangUpOffset) + m_edgeNormal * s_hangNormalOffset;
    float t = 15.0f * dt;
    float blend = t < 1.0f ? t : 1.0f;
    m_player->m_position += (targetPos - m_player->m_position) * blend;
    TurnToDirection(m_player, -m_edgeNormal, 6.5f * dt);
}

bool EdgeHang::fn_8007F058() {
    Line seg;
    seg.start = m_player->m_position;
    seg.end =
        m_player->m_position + m_player->GetForward() * (s_probeExtraDist + m_player->GetRadius());
    return !(GetHitDistance(m_player, seg, 0, 0x1A93, 0x40000, 2) < 0.0f);
}

Behavior *EdgeHang::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new EdgeHang(player);
}

void EdgeHang::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_edgeHangBehaviorDesc = {EdgeHang::Create, EdgeHang::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
