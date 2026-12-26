/* Player::Behavior::DarkSpin (class name from RTTI): dark-spin path-following behaviour. File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorDarkSpin.h"
#include "Game/AngleConversion.h"
#include "Game/EffectElement.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/fn_8000A950_near_zero.h"

namespace {

/* The speed that m_speed approaches (name inferred). */
const float s_maxSpeed = MetersToUnits(34.0f);

} // namespace

namespace Player {
namespace Behavior {

const char *DarkSpin::s_name = "DarkSpin";

DarkSpin::DarkSpin(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x13) {}

DarkSpin::~DarkSpin() {}

bool DarkSpin::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void DarkSpin::Initialize(int, const InitializeArgs &args) {
    const InitializeArgsDarkSpin &darkSpinArgs = static_cast<const InitializeArgsDarkSpin &>(args);
    fn_80076A58(&m_handle, darkSpinArgs.field_0x8);
    fn_800ABAA4(&m_handle, true);
    m_speed = m_player->field_0x18.Length();
    m_up = m_player->fn_80079698();
    m_player->fn_8007922C();
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Set(PlayerStatus::NoChaosPower);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::OnGround);
#if !defined(VERSION_GUPE8P)
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPathUntilLeft);
#endif
    m_player->field_0x230->fn_8006CB7C(0xC, 0.0f);
    m_player->field_0x240->PlaySound(0x1D);
    m_sound = m_player->field_0x240->PlayLoopSound(0x1E, this);
    m_state = 0;
}

void DarkSpin::fn_802EB454(int) {
    m_player->fn_800791BC();
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Reset(PlayerStatus::NoChaosPower);
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPathUntilLeft);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    fn_8007684C(&m_handle);
    float zeroRad = DegreesToRadians(0.0f);
    m_player->m_rotation.x = zeroRad;
    m_player->m_rotation.z = zeroRad;
    m_sound.Stop();
    fn_8007D080();
}

void DarkSpin::fn_80072420(CharCommand *) {}

void DarkSpin::Update(float dt) {
    switch (m_state) {
    case 0:
        fn_8007D0FC();
        m_state = 1;
        break;
    case 1:
        if (!fn_8007D1DC(dt)) {
            m_state = 2;
        }
        break;
    case 2: {
        Vector3 up;
        if (fn_8007646C(&m_handle)) {
            fn_800ABAE8(&m_handle, 0, 0, &up);
        } else {
            up = m_player->fn_80079698();
        }
        m_player->field_0x240->PlaySound(0x1F);
        m_sound.Stop();
        fn_8007D080();
        m_player->field_0x22C->fn_800A7F14(InitializeArgsJump(up));
        return;
    }
    }

    if (!m_effect.expired()) {
        if (m_player->fn_80073A20()) {
            m_effect.lock()->SetFlags(::Effect::System::ELEMENT_FLAG_8);
        } else {
            m_effect.lock()->ClearFlags(::Effect::System::ELEMENT_FLAG_8);
        }
    }
}

bool DarkSpin::fn_8007D1DC(float dt) {
    m_speed += 0.05f * (s_maxSpeed - m_speed);
    if (fn_8007646C(&m_handle) && fn_800ABB14(&m_handle, dt * m_speed)) {
        fn_8007D164(dt);
    } else {
        return false;
    }
    if (!fn_8000A950(dt)) {
        m_player->field_0x18 = (m_player->m_position - m_player->field_0xD0) * (1.0f / dt);
    }
    return true;
}

void DarkSpin::fn_8007D164(float) {
    Vector3 pos;
    fn_800ABAE8(&m_handle, &pos, &m_forward, &m_up);
    m_player->m_position = pos;
    m_player->m_rotation = fn_8040F364(m_forward, m_up);
}

void DarkSpin::fn_8007D0FC() {
    if (m_effect.expired()) {
        m_effect = fn_800A2854(m_player->field_0x23C, 0, 0x5E);
    }
}

void DarkSpin::fn_8007D080() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }
}

void DarkSpin::fn_80076CA4() {}

Behavior *DarkSpin::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new DarkSpin(player);
}

void DarkSpin::fn_8007D030(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFACC = {
    Player::Behavior::DarkSpin::Create, Player::Behavior::DarkSpin::fn_8007D030, 0};
