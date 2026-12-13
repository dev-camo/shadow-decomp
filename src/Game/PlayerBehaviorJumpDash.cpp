/* Player::Behavior::JumpDash (class name from RTTI): player jump-dash behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorJumpDash.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerBehaviorWallHang.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/fn_802285A0.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

static const char *s_name = "JumpDash";

JumpDash::JumpDash(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 6) {}

JumpDash::~JumpDash() {}

/* NonMatching residual: r3 and r4 are swapped when indexing lbl_804F1834[m_player->field_0x64]
 * (original loads m_player into r4 and lbl_804F1834 into r3; candidate puts m_player in r3 and
 * lbl_804F1834 in r4 because both vregs tie at degree 3 and m_player is allocated first). */
bool JumpDash::fn_802EB530(int, const InitializeArgs &) {
    if (m_player->field_0xA0.Test(2)) {
        return lbl_804F1834[m_player->field_0x64].field_0x9;
    }
    return false;
}

void JumpDash::fn_802EB4B8(int, const InitializeArgs &) {
    m_player->field_0xA8.Set(5);
    m_player->field_0xA8.Reset(0x32);
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x25)) {
        m_player->field_0xA0.Set(7);
        m_player->field_0x230->fn_8006CB7C(0x2C, 5.0f);
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
            fn_80093AF8(m_player, 1.0f);
        }
    } else {
        m_player->field_0xA8.Set(0);
        m_player->field_0x230->fn_8006CB7C(6, 5.0f);
        fn_80086228(&m_player->field_0x68,
                    CollisionEventCallback(boost::bind(&JumpDash::fn_800880F8, this, _1)));
    }
    m_state = 0;
    m_player->field_0x240->fn_80305CA8(4);
    fn_800A2D54(m_player->field_0x23C, 5.0f);
    m_player->field_0xA8.Set(0x35);
    fn_80077950(m_player->field_0x234, 5);
}

void JumpDash::fn_802EB454(int) {
    m_player->field_0xA8.Reset(0);
    m_player->field_0xA8.Reset(5);
    m_player->field_0xA0.Reset(7);
    fn_800858B0(&m_player->field_0x68);
    fn_800A2D30(m_player->field_0x23C);
    m_player->field_0xA8.Reset(0x35);
    fn_8007792C(m_player->field_0x234);
}

void JumpDash::Update(float dt) {
    Fn8040Vector3 forward(fn_800796DC(m_player.get()));
    switch (m_state) {
    case 0:
        m_timer = 0.4f;
        m_accelTimer = 2.0f;
        AddVector(&m_player->field_0x18, forward * 180.0f);
        m_state++;
        /* fall through */
    case 1:
        m_accelTimer -= dt;
        if (m_accelTimer < 0.0f) {
            m_state++;
        } else {
            AddVector(&m_player->field_0x24, forward * 430.0f);
        }
        break;
    case 2:
        break;
    }
    AddVector(&m_player->field_0x24, m_player->field_0xB8 * 220.0f);
    fn_80079720(m_player.get());
    fn_80093AF8(m_player, 6.5f * dt);
    fn_8009728C(m_player, 0);
    m_timer -= dt;
    if (m_timer <= 0.0f) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
    }
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(3));
    }
}

/* Residual (NonMatching): fn_800880F8 matches 100.0%, but PlayerBehaviorWallHang.h declares
 * InitializeArgsWallHang's constructor and destructor non-inline so WallHang and WallJump stay
 * unchanged, leaving this object without those two out-of-line copies (USA (GUPE8P) 0x800881D0
 * and 0x80088240). */
void JumpDash::fn_800880F8(CollisionEventArgs &event) {
    SonicteamUSA::System::Collision::CollisionResult *result = event.field_0x8;
    u32 attr = fn_80026588(result) & 0x0FFFFFFF;
    if ((attr & lbl_805E4518) == 0 && (attr & lbl_805E4514) != 0) {
        Fn8040Vector3 normal(*fn_8001E9C4(result->hit));
        if (m_player->field_0x22C->fn_800A7F14(InitializeArgsWallHang(normal, event.field_0xC))) {
            return;
        }
    }
    m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
}

Behavior *JumpDash::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new JumpDash(player);
}

void JumpDash::fn_800880AC(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B07A4 = {
    Player::Behavior::JumpDash::Create, Player::Behavior::JumpDash::fn_800880AC, 0};
