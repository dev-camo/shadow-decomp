/* Player::Behavior::WallJump (class name from RTTI): player wall-jump behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorWallJump.h"
#include "Game/Player.h"
#include "Game/PlayerBehaviorWallHang.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "boost/bind.hpp"

using Sonicteam::System::Geometry::Line;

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
    const InitializeArgsWallJump *wjArgs = dynamic_cast<const InitializeArgsWallJump *>(&args);
    m_player->m_collisionEventHandler = boost::bind(&WallJump::fn_80092500, this, _1);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_WALL_JUMP, 10.0f);
    m_jumpDir = wjArgs->field_0x14;
    field_0x34 = 0;
    if (fn_80092694(wjArgs->field_0x8, wjArgs->field_0x14)) {
        m_timer = 4.0f;
        m_player->field_0x18 = m_jumpDir * 200.0f;
        fn_800A2D54(m_player->m_effect, 5.0f);
    } else {
        m_player->m_status.Set(PlayerStatus::Gravity);
        m_timer = 0.75f;
        m_player->field_0x18 = m_jumpDir * 60.0f;
    }
    m_player->m_sound->PlaySound(3);
}

void WallJump::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::JumpDash);
    m_player->m_collisionEventHandler.Clear();
    fn_800A2D30(m_player->m_effect);
}

void WallJump::Update(float dt) {
    m_timer -= dt;
    if (m_timer < 0.0f) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    if (m_player->m_status.Test(PlayerStatus::Gravity)) {
        m_player->field_0x24 += m_jumpDir * 400.0f;
    } else {
        m_player->field_0x24 += m_jumpDir * 450.0f;
        if (!fn_800925FC(m_player->m_position, m_player->field_0x18.Normalized() * 113.6f)) {
            m_timer = 0.0f;
        }
    }
    m_player->UpdatePosition();
    m_player->m_status.Reset(PlayerStatus::HasInput);
    TurnToMoveDirection(m_player, 20.0f * dt);
    m_prevVel = m_player->field_0x18;
    MoveWithCollision(m_player, 0);
    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Landing));
    }
}

bool WallJump::fn_80092694(const Vector3 &wallNormal, const Vector3 &jumpDir) {
    Vector3 dir(jumpDir.Normalized());
    float scale = 80.0f;
    float dot = Dot(dir, wallNormal);
    dir *= scale * (1.0f / dot);
    return fn_800925FC(m_player->m_position, dir);
}

bool WallJump::fn_800925FC(const Vector3 &pos, const Vector3 &offset) {
    Line seg(pos, pos + offset);
#ifdef SHADOW_MATCHING
    /* Left uninitialized in the matching build as in the original: when FindLineHit finds no usable
     * hit, it leaves attr untouched and the bit test below reads an indeterminate value. */
    u32 attr;
#else
    u32 attr = 0;
#endif
    FindLineHit(m_player, 0, 0, 0, &attr, 0, seg, 0, 0x1A93, 0x40000, 2);
    if (attr & g_wallHangAttribute) {
        return true;
    }
    return false;
}

void WallJump::fn_80092500(CollisionEventArgs &event) {
    SonicteamUSA::System::Collision::CollisionResult *result = event.result;
    UnkProbeHit_8001E9BC *hit = result->GetHit();
    u32 attr = result->GetRangeAttr();
    if (Dot(hit->GetNormal(), m_prevVel) > 0.0f) {
        return;
    }
    if (!m_player->m_status.Test(PlayerStatus::Gravity) && (attr & g_noWallHangAttribute) == 0 &&
        (attr & g_wallHangAttribute) != 0) {
        Vector3 normal(hit->GetFaceNormal());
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
