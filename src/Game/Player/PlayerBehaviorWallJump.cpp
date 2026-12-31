/* Player::Behavior::WallJump (class name from RTTI): the player jumps off a wall. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerBehaviorWallJump.h"
#include "Game/Collision/CollisionResult.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBehaviorWallHang.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/SoundBase.h"
#include "boost/bind.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionDetail;

namespace Player {
namespace Behavior {

static const char *s_name = "WallJump";

WallJump::WallJump(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::WallJump) {}

WallJump::~WallJump() {}

void WallJump::OnCommand(CharCommand *) {}

bool WallJump::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void WallJump::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsWallJump *jumpArgs = dynamic_cast<const InitializeArgsWallJump *>(&args);
    m_player->m_collisionEventHandler = boost::bind(&WallJump::OnCollision, this, _1);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_WALL_JUMP, 10.0f);
    m_jumpDir = jumpArgs->m_direction;
    field_0x34 = 0;
    if (HasOppositeWall(jumpArgs->m_wallNormal, jumpArgs->m_direction)) {
        m_timer = 4.0f;
        m_player->m_velocity = m_jumpDir * 200.0f;
        m_player->m_effect->StartBelt(5.0f);
    } else {
        m_player->m_status.Set(PlayerStatus::Gravity);
        m_timer = 0.75f;
        m_player->m_velocity = m_jumpDir * 60.0f;
    }
    m_player->m_sound->PlaySound(3);
}

void WallJump::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::JumpDash);
    m_player->m_collisionEventHandler.Clear();
    m_player->m_effect->StopBelt();
}

void WallJump::Update(float dt) {
    m_timer -= dt;
    if (m_timer < 0.0f) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    if (m_player->m_status.Test(PlayerStatus::Gravity)) {
        m_player->m_acceleration += m_jumpDir * 400.0f;
    } else {
        m_player->m_acceleration += m_jumpDir * 450.0f;
        if (!HitsHangWall(m_player->m_position, m_player->m_velocity.Normalized() * 113.6f)) {
            m_timer = 0.0f;
        }
    }
    m_player->UpdatePosition();
    m_player->m_status.Reset(PlayerStatus::HasInput);
    TurnToMoveDirection(m_player, 20.0f * dt);
    m_prevVel = m_player->m_velocity;
    MoveWithCollision(m_player, 0);
    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Landing));
    }
}

bool WallJump::HasOppositeWall(const Vector3 &wallNormal, const Vector3 &direction) {
    Vector3 dir(direction.Normalized());
    float scale = 80.0f;
    float dot = Dot(dir, wallNormal);
    dir *= scale * (1.0f / dot);
    return HitsHangWall(m_player->m_position, dir);
}

bool WallJump::HitsHangWall(const Vector3 &position, const Vector3 &offset) {
    Line seg(position, position + offset);
#ifdef SHADOW_MATCHING
    /* As in the original: without a hit FindLineHit stores nothing, and the test below reads this
     * uninitialized value. */
    u32 attr;
#else
    u32 attr = 0;
#endif
    FindLineHit(m_player, 0, 0, 0, &attr, 0, seg, 0, 0x1A93, 0x40000, CULLING_GROUP_PLAYER);
    if (attr & g_wallHangAttribute) {
        return true;
    }
    return false;
}

void WallJump::OnCollision(CollisionEventArgs &event) {
    SonicteamUSA::System::Collision::CollisionResult *result = event.result;
    CollisionDetail *detail = result->GetDetail();
    u32 attr = result->GetRangeAttr();
    if (Dot(detail->GetNormal(), m_prevVel) > 0.0f) {
        return;
    }
    if (!m_player->m_status.Test(PlayerStatus::Gravity) && (attr & g_noWallHangAttribute) == 0 &&
        (attr & g_wallHangAttribute) != 0) {
        Vector3 normal(detail->GetFaceNormal());
        m_player->m_executer->ChangeBehavior(InitializeArgsWallHang(normal, event.charInfo));
    } else {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
    }
}

Behavior *WallJump::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new WallJump(player);
}

void WallJump::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_wallJumpBehaviorDesc = {WallJump::Create, WallJump::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
