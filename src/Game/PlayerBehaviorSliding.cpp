/* Player::Behavior::Sliding (class name from RTTI): sliding behaviour. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorSliding.h"
#include "Game/CharCommand.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerBehaviorLanding.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Sliding";

/* Matching workaround: UnkStartupFloat_800E2570 produces the dynamic startup float initializers
 * in __sinit_PlayerBehaviorSliding_cpp (USA 0x8008E10C) and .ctors entry (USA 0x804A9CCC),
 * placing s_minHeight (2.0f) and s_heightStep (10.0f) in .sbss (USA 0x805EE4A0/0x805EE4A4)
 * instead of folding them into .sdata2. Revisit when the original startup initializer expression
 * is identified. */
static const float s_minHeight = UnkStartupFloat_800E2570(2.0f).value;
static const float s_heightStep = UnkStartupFloat_800E2570(10.0f).value;

Sliding::Sliding(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x7) {}

Sliding::~Sliding() {}

bool Sliding::fn_802EB530(int previousId, const InitializeArgs &) {
    return previousId != 0x7;
}

void Sliding::fn_802EB4B8(int, const InitializeArgs &) {
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 7);
    m_player->field_0xA0.Set(1);
    m_player->field_0x230->fn_8006CB7C(8, 10.0f);
    m_player->field_0x230->fn_800AA7B8(1.0f);
    m_savedHeight = m_player->field_0x274;
    m_state = 0;
    m_slowFrames = 0;
    m_player->field_0x240->fn_80305CA8(9);
    fn_8008D9B0();
}

void Sliding::fn_802EB454(int) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 7);
    m_player->field_0xA0.Reset(1);
    m_player->SetField0x274(m_savedHeight);
    fn_8008D960();
}

void Sliding::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x104:
        if (fn_8008D888()) {
            Fn8040Vector3 jumpDir(fn_80079698(m_player.get()) * 2.0f - fn_800796DC(m_player.get()));
            fn_8040CE74(&jumpDir);
            m_player->field_0x22C->fn_800A7F14(InitializeArgsJump(jumpDir));
        }
        command->m_flags |= 0x2;
        break;
    case 0x113:
        if (!fn_8008D888()) {
            m_player->field_0x240->fn_80305CA8(0);
            command->m_flags |= 0x2;
        }
        break;
    }
}

void Sliding::Update(float dt) {
    switch (m_state) {
    case 0:
        fn_8008DA84(dt);
        break;
    case 1:
        fn_8008DA10(dt);
        break;
    }

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
        m_player->field_0xA0.Set(1);
    } else {
        m_player->field_0xA0.Reset(1);
    }

    Fn8040Vector3 perp;
    Fn8040Vector3 parallel;
    fn_8040F990(&parallel, &perp, m_player->field_0x18, m_player->field_0x1C8);
    if (fn_8040CF2C(parallel) > fn_8040CF2C(perp)) {
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgsGround(false));
        } else {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        }
    }
}

void Sliding::fn_8008DA84(float dt) {
    fn_8008D8C4(true);
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
        UnkRotation3 rot = m_player->m_rotation;
        fn_80093AF8(m_player, 2.0f * dt);
        m_player->field_0x18 = fn_8040D0AC(m_player->field_0x18, -rot.y);
        m_player->field_0x18 = fn_8040D118(m_player->field_0x18, -rot.x);
        m_player->field_0x18 = fn_8040D044(m_player->field_0x18, -rot.z);
        m_player->field_0x18 = fn_8040D044(m_player->field_0x18, m_player->m_rotation.z);
        m_player->field_0x18 = fn_8040D118(m_player->field_0x18, m_player->m_rotation.x);
        m_player->field_0x18 = fn_8040D0AC(m_player->field_0x18, m_player->m_rotation.y);
    } else {
        fn_80093BA0(m_player, m_player->field_0x18, 2.0f * dt);
    }

    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);
    if (fn_800A9E1C(m_player)) {
        m_slowFrames++;
    }
    if (m_slowFrames > 0 && fn_8040CF2C(m_player->field_0x18) < 22500.0f) {
        if (fn_8008D888()) {
            fn_8008D960();
            m_player->field_0x230->fn_8006CB7C(0, 5.0f);
            m_state = 1;
        } else {
            m_player->field_0x18 = fn_8040CEE8(m_player->field_0x18) * 150.0f;
        }
    }
}

void Sliding::fn_8008DA10(float) {
    if (fn_8008D8C4(false)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgsGround(false));
    }
    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);
}

void Sliding::fn_8008D9B0() {
    fn_800A2D54(m_player->field_0x23C, s_minHeight - 0.01f * 10.0f);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x35);
    fn_80077950(m_player->field_0x234, 6);
}

void Sliding::fn_8008D960() {
    fn_800A2D30(m_player->field_0x23C);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x35);
    fn_8007792C(m_player->field_0x234);
}

bool Sliding::fn_8008D8C4(bool lower) {
    bool reached = false;
    float height = m_player->field_0x274;
    if (lower) {
        height -= s_heightStep;
        if (height <= s_minHeight) {
            height = s_minHeight;
            reached = true;
        }
    } else {
        height += s_heightStep;
        if (height >= m_savedHeight) {
            height = m_savedHeight;
            reached = true;
        }
    }
    m_player->SetField0x274(height);
    return reached;
}

bool Sliding::fn_8008D888() {
    return fn_80096D3C(m_player, 2.0f * m_savedHeight - m_player->field_0x274);
}

void Sliding::fn_80076CA4() {}

Behavior *Sliding::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Sliding(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_8008D838(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0D08 = {
    Player::Behavior::Sliding::Create, fn_8008D838, 0};
