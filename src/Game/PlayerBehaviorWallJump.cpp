/* Player::Behavior::WallJump (class name from RTTI): player wall-jump behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorWallJump.h"
#include "Game/Player.h"
#include "Game/PlayerBehaviorWallHang.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/fn_800979E8.h"
#include "boost/bind.hpp"

using Sonicteam::System::Geometry::Line;

namespace Player {
namespace Behavior {

static const char *s_name = "WallJump";

WallJump::WallJump(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x10) {}

WallJump::~WallJump() {}

void WallJump::fn_80072420(CharCommand *) {}

bool WallJump::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void WallJump::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsWallJump *wjArgs = dynamic_cast<const InitializeArgsWallJump *>(&args);
    fn_80086228(&m_player->field_0x68, boost::bind(&WallJump::fn_80092500, this, _1));
    m_player->field_0x230->fn_8006CB7C(0x10, 10.0f);
    m_jumpDir = wjArgs->field_0x14;
    field_0x34 = 0;
    if (fn_80092694(wjArgs->field_0x8, wjArgs->field_0x14)) {
        m_timer = 4.0f;
        m_player->field_0x18 = m_jumpDir * 200.0f;
        fn_800A2D54(m_player->field_0x23C, 5.0f);
    } else {
        m_player->field_0xA8.Set(0);
        m_timer = 0.75f;
        m_player->field_0x18 = m_jumpDir * 60.0f;
    }
    m_player->field_0x240->fn_80305CA8(3);
}

void WallJump::fn_802EB454(int) {
    m_player->field_0xA8.Reset(0);
    m_player->field_0xA8.Reset(5);
    fn_800858B0(&m_player->field_0x68);
    fn_800A2D30(m_player->field_0x23C);
}

void WallJump::Update(float dt) {
    m_timer -= dt;
    if (m_timer < 0.0f) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0)) {
        AddVector(&m_player->field_0x24, m_jumpDir * 400.0f);
    } else {
        AddVector(&m_player->field_0x24, m_jumpDir * 450.0f);
        if (!fn_800925FC(m_player->m_position, fn_8040CEE8(m_player->field_0x18) * 113.6f)) {
            m_timer = 0.0f;
        }
    }
    fn_80079720(m_player.get());
    m_player->field_0xA8.Reset(0x1B);
    fn_80093AF8(m_player, 20.0f * dt);
    m_prevVel = m_player->field_0x18;
    fn_8009728C(m_player, 0);
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(3));
    }
}

bool WallJump::fn_80092694(const Fn8040Vector3 &wallNormal, const Fn8040Vector3 &jumpDir) {
    Fn8040Vector3 dir(fn_8040CEE8(jumpDir));
    float scale = 80.0f;
    float dot = fn_8040CF90(dir, wallNormal);
    fn_8040CE38(&dir, scale * (1.0f / dot));
    return fn_800925FC(m_player->m_position, dir);
}

bool WallJump::fn_800925FC(const Fn8040Vector3 &pos, const Fn8040Vector3 &offset) {
    Line seg(pos, pos + offset);
#ifdef SHADOW_MATCHING
    /* Left uninitialized in the matching build as in the original: when fn_800979E8 finds no
     * usable hit, it leaves attr untouched and the bit test below reads an indeterminate value. */
    u32 attr;
#else
    u32 attr = 0;
#endif
    fn_800979E8(m_player, 0, 0, 0, &attr, 0, &seg, 0, 0x1A93, 0x40000, 2);
    if (attr & lbl_805E4514) {
        return true;
    }
    return false;
}

void WallJump::fn_80092500(CollisionEventArgs &event) {
    SonicteamUSA::System::Collision::CollisionResult *result = event.field_0x8;
    UnkProbeHit_8001E9BC *hit = result->hit;
    u32 attr = fn_80026588(result) & 0x0FFFFFFF;
    if (fn_8040CF90(*fn_800266D4(hit), m_prevVel) > 0.0f) {
        return;
    }
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0) && (attr & lbl_805E4518) == 0 &&
        (attr & lbl_805E4514) != 0) {
        Fn8040Vector3 normal(*fn_8001E9C4(hit));
        m_player->field_0x22C->fn_800A7F14(InitializeArgsWallHang(normal, event.field_0xC));
    } else {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
    }
}

Behavior *WallJump::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new WallJump(player);
}

void WallJump::fn_800924B4(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B13DC = {
    &Player::Behavior::WallJump::Create,
    &Player::Behavior::WallJump::fn_800924B4,
    0,
};
