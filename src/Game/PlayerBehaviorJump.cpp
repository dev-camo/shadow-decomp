/* Player::Behavior::Jump (class name from RTTI): Jump behaviour. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * NonMatching: 11 of 14 functions match (4,052 bytes at USA (GUPE8P) 0x800870D8-0x800880AC).
 * Remaining residuals:
 * - Update (0x800871D8) and fn_80088094: MSL <algorithm> marks std::max inline, so Update expands
 *   std::max(--m_noLandFrames, 0) instead of calling an out-of-line std::max<int> copy at
 *   0x80088094 (same residual as Game/ThreatObjHolder.cpp).
 * - fn_802EB4B8 (0x800877C0): two codegen differences in the tail: one extra mr r4, r3 before
 *   dereferencing m_player->GetField0x60() for groundVel * (*m_player->GetField0x60()), and an
 *   r3/r4 register swap loading s_jumpParams[m_player->field_0x64].canBall. */
#include "Game/PlayerBehaviorJump.h"
#include "Game/CharCommand.h"
#include "Game/EffectElement.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/fn_802285A0.h"
#include "Game/fn_8040_vector_types.h"
#include <algorithm>

namespace {

/* Per-character jump parameters indexed by m_player->field_0x64 (20 entries, USA (GUPE8P)
 * 0x804B0558; field and struct names inferred). */
struct JumpParam {
    /* 0x0 */ float initialSpeed;
    /* 0x4 */ float holdAccel;
    /* 0x8 */ bool canBall;
};

const JumpParam s_jumpParams[20] = {
    {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true},
    {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true},
    {100.0f, 270.0f, true}, {75.0f, 0.0f, false},   {100.0f, 270.0f, true}, {100.0f, 270.0f, true},
    {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true},
    {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true},
};

} // namespace

namespace Player {
namespace Behavior {

static const char *s_name = "Jump";

Jump::Jump(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 5) {}

Jump::~Jump() {}

void Jump::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x105:
        m_flags.Reset(4);
        m_holdTimer = 0.0f;
        command->m_flags |= 2;
        break;
    }
}

bool Jump::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Jump::fn_802EB4B8(int previousId, const InitializeArgs &args) {
    const InitializeArgsJump *jumpArgs = dynamic_cast<const InitializeArgsJump *>(&args);
    m_player->field_0xA8.Reset(2);
    m_player->field_0xA8.Set(4);
    m_player->field_0xA8.Set(0);
    m_player->field_0xA0.Set(3);
    m_player->field_0xA0.Set(6);
    m_state = 0;
    if (jumpArgs->field_0x8.x * jumpArgs->field_0x8.x +
            jumpArgs->field_0x8.y * jumpArgs->field_0x8.y +
            jumpArgs->field_0x8.z * jumpArgs->field_0x8.z <
        0.0001f) {
        m_jumpDir = fn_80079698(m_player.get());
    } else {
        m_jumpDir = jumpArgs->field_0x8;
    }
    m_flags.Clear();
    m_flags.Set(1);
    m_flags.Set(0);
    m_holdTimer = 0.75f;
    m_flags.Set(4);
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B) &&
        fn_8006CD78(m_player->field_0xA8.field_0x0, 0x3C)) {
        m_flags.Reset(1);
        m_flags.Reset(0);
        m_player->field_0xA8.Set(0x45);
        m_holdTimer = 0.0f;
        m_flags.Reset(4);
        Fn8040Vector3 horizVel;
        fn_8040F990(0, &horizVel, m_player->field_0x18, m_player->field_0xF4);
        fn_8040CE74(&horizVel);
        switch (fn_80093C60(m_player, &horizVel)) {
        case 0:
            m_player->field_0x230->fn_8006CB7C(5, 2.0f);
            m_flags.Set(0);
            break;
        case 3:
            m_player->field_0x230->fn_8006CB7C(7, 2.0f);
            break;
        case 1:
            m_player->field_0x230->fn_8006CB7C(7, 2.0f);
            break;
        case 2:
            m_player->field_0x230->fn_8006CB7C(7, 2.0f);
            break;
        }
        m_jumpDir = horizVel + m_player->field_0xF4 * 1.0f;
        fn_8040CE74(&m_jumpDir);
        m_flags.Set(2);
        /* Original stores fn_80093FC0(m_player) and immediately overwrites it with
         * fn_800796DC(m_player.get()). */
        m_facing = fn_80093FC0(m_player);
        m_facing = fn_800796DC(m_player.get());
        m_player->field_0x240->fn_80305CA8(2);
        fn_8040F990(0, &m_player->field_0x18, m_player->field_0x18, m_jumpDir);
        AddVector(&m_player->field_0x18, m_jumpDir * 200.0f);
    } else if (previousId == 0x13) {
        m_flags.Reset(1);
        m_flags.Set(0);
        m_holdTimer = 0.0f;
        m_flags.Reset(4);
        m_player->field_0x18 = m_jumpDir * s_jumpParams[m_player->field_0x64].initialSpeed;
    } else if (previousId == 7) {
        m_player->field_0x230->fn_8006CB7C(7, 2.0f);
        fn_8040CE60(&m_player->field_0x18);
        AddVector(&m_player->field_0x18, m_jumpDir * 200.0f);
        m_flags.Reset(1);
        m_flags.Reset(0);
        m_holdTimer = 0.0f;
        m_flags.Reset(4);
        m_player->field_0x240->fn_80305CA8(2);
    } else if (previousId == 0x1B) {
        m_flags.Reset(1);
        m_flags.Set(0);
        m_holdTimer = 0.0f;
        m_flags.Reset(4);
        m_flags.Set(5);
        m_player->field_0xA8.Set(0x43);
        if (jumpArgs->field_0x8.x * jumpArgs->field_0x8.x +
                jumpArgs->field_0x8.y * jumpArgs->field_0x8.y +
                jumpArgs->field_0x8.z * jumpArgs->field_0x8.z <
            0.0001f) {
            m_jumpDir = m_player->field_0xE8;
        }
        m_player->field_0x18 = m_jumpDir * s_jumpParams[m_player->field_0x64].initialSpeed;
        m_player->field_0x230->fn_8006CB7C(5, 2.0f);
    } else {
        Fn8040Vector3 par;
        Fn8040Vector3 perp;
        fn_8040F990(&par, &perp, fn_8040CEE8(m_jumpDir), m_player->field_0xF4);
        m_player->field_0xA0.Set(2);
        if (fn_8040CF2C(par) > fn_8040CF2C(perp)) {
            m_player->field_0x230->fn_8006CB7C(5, 2.0f);
        } else {
            m_player->field_0x230->fn_8006CB7C(6, 2.0f);
            m_flags.Reset(0);
            m_flags.Set(3);
            m_player->field_0xA8.Set(0x38);
        }
        m_player->field_0x240->fn_80305CA8(1);
        fn_8040F990(0, &m_player->field_0x18, m_player->field_0x18, m_jumpDir);
        AddVector(&m_player->field_0x18,
                  m_jumpDir * s_jumpParams[m_player->GetField0x64()].initialSpeed);
    }
    Fn8040Vector3 groundVel(fn_80078D58(m_player.get()));
    if (fn_8040CF90(groundVel, m_player->field_0x18) >= 0.0f) {
        AddVector(&m_player->m_position, groundVel * (*m_player->GetField0x60()));
        AddVector(&m_player->field_0x18, groundVel);
    }
    m_noLandFrames = 10;
    if (!s_jumpParams[m_player->field_0x64].canBall) {
        m_flags.Reset(0);
    }
    m_player->field_0xA8.Set(0x35);
    fn_80077950(m_player->field_0x234, 4);
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E)) {
        m_holdTimer = 0.0f;
        m_flags.Reset(4);
        m_flags.Reset(0);
        m_player->field_0xA0.Reset(2);
    }
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x19)) {
        m_player->field_0xA0.Set(7);
    }
}

void Jump::fn_802EB454(int) {
    m_player->field_0xA8.Reset(0);
    m_player->field_0xA8.Reset(4);
    m_player->field_0xA0.Reset(3);
    m_player->field_0xA0.Reset(2);
    m_player->field_0xA0.Reset(6);
    m_player->field_0xA0.Reset(7);
    m_player->field_0xA8.Reset(0x38);
    m_player->field_0xA8.Reset(0x43);
    m_player->field_0xA8.Reset(0x45);
    m_player->field_0xA8.Reset(0x35);
    fn_8007792C(m_player->field_0x234);
    boost::weak_ptr< ::Effect::System::EffectElement> &effect =
        m_player->field_0x230->field_0x28[0];
    if (!effect.expired()) {
        effect.lock()->SetFlags(::Effect::System::ELEMENT_STOP_REQUESTED);
    }
}

void Jump::Update(float dt) {
    if (m_player->field_0xA0.Test(7) && !fn_8006CD78(m_player->field_0xA8.field_0x0, 0x19)) {
        m_player->field_0xA0.Reset(7);
    }
    if (m_flags.Test(4) && m_holdTimer >= 0.0f) {
        m_holdTimer -= dt;
        AddVector(&m_player->field_0x24,
                  m_jumpDir * s_jumpParams[m_player->GetField0x64()].holdAccel);
    }
    switch (m_state) {
    case 0:
        m_state = 1;
        break;
    case 1:
        if (m_flags.Test(0) && fn_800A9E1C(m_player)) {
            fn_80087128();
            m_flags.Reset(0);
            m_state = 2;
        }
        /* fall through */
    case 2:
        if (m_holdTimer <= 0.0f) {
            m_flags.Reset(4);
            if (m_flags.Test(0)) {
                fn_80087128();
            }
            m_state = 3;
        }
        break;
    case 3:
        if (fn_800B7B58(m_player)) {
            m_state++;
            if (m_flags.Test(3)) {
                m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
                return;
            }
        }
        break;
    case 4:
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }
    if (m_flags.Test(5) && fn_800B7B58(m_player)) {
        m_flags.Reset(5);
        m_player->field_0xA8.Reset(0x43);
    }
    if (m_flags.Test(1)) {
        float gravity = fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E) ? 110.0f : 220.0f;
        AddVector(&m_player->field_0x24, m_player->field_0xB8 * gravity);
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
            fn_80093AF8(m_player, 6.5f * dt);
        }
    }
    if (m_flags.Test(2)) {
        fn_80093BA0(m_player, m_facing, 6.5f * dt);
    }
    fn_80079720(m_player.get());
    if (!m_flags.Test(5)) {
        fn_8009728C(m_player, 0);
    }
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 2) && m_noLandFrames == 0) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(3));
        return;
    }
    m_noLandFrames = std::max(--m_noLandFrames, 0);
    m_player->field_0xA8.Reset(2);
    if (m_flags.Test(3)) {
        Fn8040Vector3 localDir(fn_8040BEF8(&m_player->field_0x11C) *
                               fn_80016284(m_player->field_0x18));
        Fn8040Vector2 angles = fn_8040F664(localDir);
        m_player->m_rotation.x = angles.x;
        if (fn_8000A980(Dot(fn_8040CEE8(localDir), m_player->field_0xE8)) < 0.998f) {
            m_player->m_rotation.y = angles.y;
        }
        m_player->m_rotation.z = 0.0f;
    }
}

void Jump::fn_80087128() {
    if (m_player->field_0x230 != 0) {
        m_player->field_0x230->fn_8006CB7C(0xC, 2.0f);
        boost::weak_ptr< ::Effect::System::EffectElement> &effect =
            m_player->field_0x230->field_0x28[0];
        if (effect.expired()) {
            effect = fn_800A2854(m_player->field_0x23C, 0,
                                 lbl_804F1834[m_player->field_0x64].field_0x18);
        }
    }
}

void Jump::fn_80076CA4() {}

Behavior *Jump::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Jump(player);
}

void Jump::fn_800870D8(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0694 = {
    Player::Behavior::Jump::Create, Player::Behavior::Jump::fn_800870D8, 0};
