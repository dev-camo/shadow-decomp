/* Player::Behavior::Sliding (class name from RTTI): sliding behaviour. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorSliding.h"
#include "Game/CharCommand.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerBehaviorLanding.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Sliding";

/* The radius of the player's collision sphere while sliding, and how much it changes per update
 * (names inferred). */
static const float s_minRadius = MetersToUnits(0.2f);
static const float s_radiusStep = MetersToUnits(1.0f);

Sliding::Sliding(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x7) {}

Sliding::~Sliding() {}

bool Sliding::fn_802EB530(int previousId, const InitializeArgs &) {
    return previousId != 0x7;
}

void Sliding::Initialize(int, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_status.Set(PlayerStatus::Sliding);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->field_0x230->fn_8006CB7C(8, 10.0f);
    m_player->field_0x230->fn_800AA7B8(1.0f);
    m_savedRadius = m_player->m_radius;
    m_state = 0;
    m_slowFrames = 0;
    m_player->field_0x240->PlaySound(9);
    fn_8008D9B0();
}

void Sliding::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::Sliding);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->SetRadius(m_savedRadius);
    fn_8008D960();
}

void Sliding::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x104:
        if (fn_8008D888()) {
            Vector3 jumpDir(m_player->fn_80079698() * 2.0f - m_player->fn_800796DC());
            jumpDir.Normalize();
            m_player->field_0x22C->fn_800A7F14(InitializeArgsJump(jumpDir));
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x113:
        if (!fn_8008D888()) {
            m_player->field_0x240->PlaySound(0);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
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

    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_abilities.Set(PlayerAbility::Jump);
    } else {
        m_player->m_abilities.Reset(PlayerAbility::Jump);
    }

    Vector3 perp;
    Vector3 parallel;
    fn_8040F990(&parallel, &perp, m_player->field_0x18, m_player->field_0x1C8);
    if (parallel.LengthSquared() > perp.LengthSquared()) {
        if (m_player->m_status.Test(PlayerStatus::OnGround)) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgsGround(false));
        } else {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        }
    }
}

void Sliding::fn_8008DA84(float dt) {
    fn_8008D8C4(true);
    if (m_player->m_status.Test(PlayerStatus::HasInput)) {
        UnkRotation3 rot = m_player->m_rotation;
        fn_80093AF8(m_player, 2.0f * dt);
        m_player->field_0x18 = RotateY(m_player->field_0x18, -rot.y);
        m_player->field_0x18 = RotateX(m_player->field_0x18, -rot.x);
        m_player->field_0x18 = RotateZ(m_player->field_0x18, -rot.z);
        m_player->field_0x18 = RotateZ(m_player->field_0x18, m_player->m_rotation.z);
        m_player->field_0x18 = RotateX(m_player->field_0x18, m_player->m_rotation.x);
        m_player->field_0x18 = RotateY(m_player->field_0x18, m_player->m_rotation.y);
    } else {
        fn_80093BA0(m_player, m_player->field_0x18, 2.0f * dt);
    }

    m_player->fn_80079720();
    fn_8009728C(m_player, 0);
    if (fn_800A9E1C(m_player)) {
        m_slowFrames++;
    }
    if (m_slowFrames > 0 && m_player->field_0x18.LengthSquared() < 22500.0f) {
        if (fn_8008D888()) {
            fn_8008D960();
            m_player->field_0x230->fn_8006CB7C(0, 5.0f);
            m_state = 1;
        } else {
            m_player->field_0x18 = m_player->field_0x18.Normalized() * 150.0f;
        }
    }
}

void Sliding::fn_8008DA10(float) {
    if (fn_8008D8C4(false)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgsGround(false));
    }
    m_player->fn_80079720();
    fn_8009728C(m_player, 0);
}

void Sliding::fn_8008D9B0() {
    fn_800A2D54(m_player->field_0x23C, s_minRadius - MetersToUnits(0.01f));
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    fn_80077950(m_player->field_0x234, 6);
}

void Sliding::fn_8008D960() {
    fn_800A2D30(m_player->field_0x23C);
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    fn_8007792C(m_player->field_0x234);
}

bool Sliding::fn_8008D8C4(bool lower) {
    bool reached = false;
    float radius = m_player->m_radius;
    if (lower) {
        radius -= s_radiusStep;
        if (radius <= s_minRadius) {
            radius = s_minRadius;
            reached = true;
        }
    } else {
        radius += s_radiusStep;
        if (radius >= m_savedRadius) {
            radius = m_savedRadius;
            reached = true;
        }
    }
    m_player->SetRadius(radius);
    return reached;
}

bool Sliding::fn_8008D888() {
    return fn_80096D3C(m_player, 2.0f * m_savedRadius - m_player->m_radius);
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
