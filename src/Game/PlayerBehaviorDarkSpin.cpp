/* Player::Behavior::DarkSpin (class name from RTTI): dark-spin path-following behaviour. File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorDarkSpin.h"
#include "Game/AngleConversion.h"
#include "Game/EffectElement.h"
#include "Game/Player.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8000A950_near_zero.h"

namespace {

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * expression that places this target speed constant (340.0f) in .sbss and initializes it in
 * __sinit_\PlayerBehaviorDarkSpin_cpp (USA 0x8007D794 / 0x805EE3C0). A plain float constant
 * folds into .sdata2 and drops the .ctors initializer. Revisit when the original runtime
 * initializer is identified. */
const float s_maxSpeed = UnkStartupFloat_800E2570(340.0f).value;

} // namespace

namespace Player {
namespace Behavior {

const char *DarkSpin::s_name = "DarkSpin";

} // namespace Behavior
} // namespace Player

/* Sound-handle default construction (emitted at USA 0x8007D770, right after DarkSpin::DarkSpin). */
UnkSoundHandle_801D3DC8::UnkSoundHandle_801D3DC8()
    : field_0x0(0), field_0x4(0), field_0x6(0), field_0x8(0), field_0xA(0), field_0xB(0),
      field_0x18(0) {}

namespace Player {
namespace Behavior {

DarkSpin::DarkSpin(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x13) {}

DarkSpin::~DarkSpin() {}

bool DarkSpin::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

} // namespace Behavior
} // namespace Player

/* Sound-handle copy assignment (emitted at USA 0x8007D624, between DarkSpin::fn_802EB4B8 and
 * DarkSpin::fn_802EB530). */
UnkSoundHandle_801D3DC8 &UnkSoundHandle_801D3DC8::operator=(const UnkSoundHandle_801D3DC8 &other) {
    field_0x0 = other.field_0x0;
    field_0x4 = other.field_0x4;
    field_0x6 = other.field_0x6;
    field_0x8 = other.field_0x8;
    field_0xA = other.field_0xA;
    field_0xB = other.field_0xB;
    field_0xC = other.field_0xC;
    field_0x18 = other.field_0x18;
    return *this;
}

namespace Player {
namespace Behavior {

void DarkSpin::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsDarkSpin &darkSpinArgs = static_cast<const InitializeArgsDarkSpin &>(args);
    fn_80076A58(&m_handle, darkSpinArgs.field_0x8);
    fn_800ABAA4(&m_handle, true);
    m_speed = fn_8040CF50(m_player->field_0x18);
    m_up = fn_80079698(m_player.get());
    fn_8007922C(m_player.get());
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x31);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x34);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x38);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x2);
#if !defined(VERSION_GUPE8P)
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x32);
#endif
    m_player->field_0x230->fn_8006CB7C(0xC, 0.0f);
    m_player->field_0x240->fn_80305CA8(0x1D);
    m_sound = m_player->field_0x240->fn_80305C50(0x1E, this);
    m_state = 0;
}

void DarkSpin::fn_802EB454(int) {
    fn_800791BC(m_player.get());
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x31);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x34);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x32);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x38);
    fn_8007684C(&m_handle);
    float zeroRad = DegreesToRadians(0.0f);
    m_player->m_rotation.x = zeroRad;
    m_player->m_rotation.z = zeroRad;
    m_sound.fn_801D455C();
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
        Fn8040Vector3 up;
        if (fn_8007646C(&m_handle)) {
            fn_800ABAE8(&m_handle, 0, 0, &up);
        } else {
            up = fn_80079698(m_player.get());
        }
        m_player->field_0x240->fn_80305CA8(0x1F);
        m_sound.fn_801D455C();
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
    Fn8040Vector3 pos;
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
