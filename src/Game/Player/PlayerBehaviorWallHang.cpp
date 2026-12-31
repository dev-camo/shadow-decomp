/* Player::Behavior::WallHang (class name from RTTI): the player holds on to a wall at its side,
 * runs along it or jumps off. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorWallHang.h"
#include "Game/Player/GroundRecord.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Player/SoundBase.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Collision/CollisionResult.h"
#include "Game/Collision/CharaColliMoveRecord.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"

using Sonicteam::System::Geometry::Line;

namespace Player {
namespace Behavior {

static const char *s_name = "WallHang";
u32 g_wallHangAttribute = 2;
u32 g_noWallHangAttribute = 0x200;

/* Added to the player's m_radius to give the length of the wall probe (name inferred). */
static const float s_wallCheckOffset = MetersToUnits(0.4f);

WallHang::WallHang(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::WallHang)
/* Matching workaround: the original leaves m_wallHitCount unset in both the constructor and
 * Initialize, and Update reads it in MODE_RUN before it resets it, also when OnCollision has not
 * been called before. Start at zero outside matching builds. Revisit if an earlier writer is
 * found. */
#ifndef SHADOW_MATCHING
      ,
      m_wallHitCount(0)
#endif
{
}

WallHang::~WallHang() {}

bool WallHang::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void WallHang::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsWallHang *wallArgs = dynamic_cast<const InitializeArgsWallHang *>(&args);
    m_player->m_status.Set(PlayerStatus::WallHang);
    m_player->m_status.Set(PlayerStatus::KeepGroundNormal);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_velocity.Clear();
    AlignToWall(wallArgs->m_wallNormal);
    m_wallNormal = wallArgs->m_wallNormal;
    m_lockTimer = 0.125f;
    m_restTime = 2.0f;
    m_mode = MODE_HANG;
    m_wallInfo = wallArgs->m_charInfo;
    {
        CharaColliMoveRecord record;
        record.Set(m_wallInfo);
        m_player->SetMoveRecord(record);
        m_player->m_status.Set(PlayerStatus::OwnMoveRecord);
    }
    m_player->m_sound->PlaySound(0x13);
    Vibration::Start(10, m_player->GetUserID());
}

void WallHang::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::WallRun);
    m_player->m_status.Reset(PlayerStatus::WallHang);
    m_player->m_status.Reset(PlayerStatus::KeepGroundNormal);
    m_player->m_status.Reset(PlayerStatus::KeepUpVector);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_collisionEventHandler.Clear();
    m_player->m_status.Reset(PlayerStatus::OwnMoveRecord);
    m_player->ClearMoveRecord();
}

void WallHang::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case PlayerCommand::TYPE_START_JUMP:
        if (m_lockTimer <= 0.0f) {
            Vector3 jumpDir(GetJumpDirection());
            CharaColliMoveRecord *record = m_player->GetMoveRecord();
            if (record) {
                boost::shared_ptr<CharInfo> wallChar(record->m_charInfo.lock());
                if (wallChar) {
                    wallChar->ReceiveCommand(
                        new WallJumpCommand(m_player->m_self, m_player->m_position));
                }
            }
            m_player->m_executer->ChangeBehavior(InitializeArgsWallJump(m_wallNormal, jumpDir));
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_START_ACTION:
        if (m_lockTimer <= 0.0f) {
            LetGo();
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void WallHang::Update(float dt) {
    m_lockTimer -= dt;
    if (m_lockTimer < 0.0f) {
        m_lockTimer = 0.0f;
    }
    m_restTime -= dt;
    if (m_restTime < 0.0f) {
        LetGo();
        return;
    }

    Vector3 inputVec;
    if (m_lockTimer <= 0.0f) {
        inputVec = m_player->m_inputVector;
    } else {
        inputVec.Clear();
    }

    Vector3 forward;
    forward = m_player->GetForward();

    bool hasInput = inputVec.LengthSquared() > 0.4f * 0.4f;
    m_inputDir = inputVec.Normalized();

    switch (m_mode) {
    case MODE_HANG:
        if (hasInput && Dot(inputVec, forward) > 0.0f) {
            m_mode = MODE_START_RUN;
        }
        {
            PlayerMotion *motion = m_player->m_motion;
            PlayerMotion::State motionState = PlayerMotion::STATE_WALL_HANG_LEFT;
            if (m_hangSide == SIDE_RIGHT) {
                motionState = PlayerMotion::STATE_WALL_HANG_RIGHT;
            }
            motion->SetMotion(motionState, 5.0f);
        }
        if (!IsWallBeside()) {
            LetGo();
        }
        break;
    case MODE_START_RUN:
        m_player->m_status.Set(PlayerStatus::Gravity);
        m_player->m_status.Set(PlayerStatus::WallRun);
        m_player->m_status.Reset(PlayerStatus::WallHang);
        m_player->m_status.Set(PlayerStatus::KeepUpVector);
        m_player->m_up = m_wallNormal;
        m_player->m_collisionEventHandler = boost::bind(&WallHang::OnCollision, this, _1);
        m_mode = MODE_RUN;
        m_restTime = 1.0f;
        {
            PlayerMotion *motion = m_player->m_motion;
            PlayerMotion::State motionState = PlayerMotion::STATE_WALL_RUN_LEFT;
            if (m_hangSide == SIDE_RIGHT) {
                motionState = PlayerMotion::STATE_WALL_RUN_RIGHT;
            }
            motion->SetMotion(motionState, 10.0f);
        }
        break;
    case MODE_RUN:
        m_player->m_acceleration += forward * 500.0f;
        m_player->UpdatePosition();
        m_player->m_up = m_wallNormal;
        if (!hasInput || Dot(inputVec, forward) <= 0.0f) {
            LetGo();
        }
        if (m_wallHitCount == 0) {
            LetGo();
        }
        m_wallHitCount = 0;
        break;
    }

    if (m_player->m_ground->isFound && m_player->m_ground->distance < 10.0f) {
        LetGo();
    }
    m_player->m_status.Set(PlayerStatus::OnGround);
    MoveWithCollision(m_player, 0);
}

void WallHang::PrintDebug() {}

void WallHang::LetGo() {
    m_player->m_velocity = m_wallNormal * 50.0f;
    m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
}

bool WallHang::IsWallBeside() {
    Line seg;
    seg.start = m_player->m_position;
    seg.end = m_player->m_position - m_wallNormal * (s_wallCheckOffset + m_player->GetRadius());
    return !(GetHitDistance(m_player, seg, 0, 0x1A93, 0x40000, CULLING_GROUP_PLAYER) < 0.0f);
}

void WallHang::OnCollision(CollisionEventArgs &event) {
    SonicteamUSA::System::Collision::CollisionResult *result = event.result;
    u32 attr = result->GetRangeAttr();
    if (attr & g_wallHangAttribute) {
        m_wallNormal = result->GetDetail()->GetFaceNormal();
        AlignToWall(m_wallNormal);
        m_wallHitCount++;
    }
}

void WallHang::AlignToWall(const Vector3 &normal) {
    Vector3 tangent(Cross(m_player->m_worldUp, normal));
    tangent.Normalize();
    Vector3 up(Cross(tangent, normal));
    up.Normalize();
    Vector3 forward(m_player->GetForward());
    if (Dot(tangent, forward) <= 0.0f) {
        tangent = -tangent;
    }
    if (Dot(up, m_player->m_worldUp) <= 0.0f) {
        up = -up;
    }
    m_hangSide = Dot(Cross(tangent, up), normal) < 0.0f ? SIDE_RIGHT : SIDE_LEFT;
    float rotY = ForwardUpToRotationZXY(tangent, up).y;
    m_player->m_rotation.y = rotY;
    m_player->m_normal = up;
}

Vector3 WallHang::GetJumpDirection() {
    if (!m_player->m_status.Test(PlayerStatus::HasInput)) {
        return m_wallNormal;
    }
    if (Dot(m_wallNormal, m_inputDir) > 0.70710677f) {
        return m_inputDir;
    }
    Vector3 forward(m_player->GetForward());
    float angle;
    if (Dot(Cross(forward, m_player->m_normal), m_wallNormal) >= 0.0f) {
        if (Dot(forward, m_inputDir) >= 0.0f) {
            angle = 45.0f * (g_pi / 180.0f);
        } else {
            angle = -45.0f * (g_pi / 180.0f);
        }
    } else {
        if (Dot(forward, m_inputDir) >= 0.0f) {
            angle = -45.0f * (g_pi / 180.0f);
        } else {
            angle = 45.0f * (g_pi / 180.0f);
        }
    }
    Matrix34 rot = GetAxisAngleMatrix(m_player->m_normal, angle);
    return rot * m_wallNormal;
}

Behavior *WallHang::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new WallHang(player);
}

void WallHang::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_wallHangBehaviorDesc = {WallHang::Create, WallHang::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
