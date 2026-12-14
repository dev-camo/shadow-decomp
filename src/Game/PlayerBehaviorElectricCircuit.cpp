/* Player::Behavior::ElectricCircuit (class name from RTTI): electric-circuit path-following
 * behaviour. File name inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/PlayerBehaviorElectricCircuit.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/Player.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/UnkObject_80169BB0.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8000A950_near_zero.h"

namespace {

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * expressions that place these speed constants (800.0f and 250.0f) in .sbss and initialize them in
 * __sinit_PlayerBehaviorElectricCircuit_cpp (USA (GUPE8P) 0x80076CE8 / 0x805EE358, 0x805EE35C).
 * Plain float constants fold into .sdata2 and drop the .ctors initializer. Revisit when the
 * original runtime initializers are identified. */
const float s_maxSpeed = UnkStartupFloat_800E2570(800.0f).value;
const float s_exitSpeed = UnkStartupFloat_800E2570(250.0f).value;

/* Matching workaround: inline wrapper of fn_8040CE38 so that m_player-> stays an out-of-line
 * boost::shared_ptr<PlayerBase>::operator->() call in Update (same pattern as AddVector in
 * fn_8040_vector_types.h and ScaleVector in PlayerBehaviorLightDash.cpp). Revisit when the
 * original vector-scaling operator is added to Fn8040Vector3. */
static inline void ScaleVector(Fn8040Vector3 *v, float s) {
    fn_8040CE38(v, s);
}

} // namespace

namespace Player {
namespace Behavior {

const char *ElectricCircuit::s_name = "ElectricCircuit";

} // namespace Behavior
} // namespace Player

namespace Player {
namespace Behavior {

ElectricCircuit::ElectricCircuit(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0x21) {}

ElectricCircuit::~ElectricCircuit() {}

bool ElectricCircuit::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

} // namespace Behavior
} // namespace Player

/* Likely UnkHandle_800ABCE8's inline copy assignment (USA (GUPE8P) 0x80076A58); defined here as a
 * global extern "C" function under its placeholder name because PlayerBehaviorDarkSpin.cpp calls
 * it by that name. */
extern "C" UnkHandle_800ABCE8 &fn_80076A58(UnkHandle_800ABCE8 *dst, const UnkHandle_800ABCE8 &src) {
    dst->m_ptr = src.m_ptr;
    return *dst;
}

namespace Player {
namespace Behavior {

void ElectricCircuit::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsElectricCircuit &ecArgs =
        static_cast<const InitializeArgsElectricCircuit &>(args);
    m_player->fn_80073600();
    fn_80076A58(&m_handle, ecArgs.field_0x8);
    fn_800ABAA4(&m_handle, ecArgs.field_0x10);
    m_speed = fn_8040CF50(m_player->field_0x18);
    m_up = fn_80079698(m_player.get());
    m_player->field_0xA8.Set(0xA);
    m_player->field_0xA8.Set(0x31);
    m_player->field_0xA8.Set(0x34);
    m_player->field_0xA8.Set(0x38);
    m_player->field_0xA8.Reset(0x2);
    m_player->field_0x230->fn_8006CB7C(6, 0.0f);
    fn_800A2AD8(m_player->field_0x23C);
    fn_8034DF48(1, -2);
    m_state = 0;
}

} // namespace Behavior
} // namespace Player

/* Likely UnkHandle_800ABCE8's inline reset helper (USA (GUPE8P) 0x8007684C); defined here as a
 * global extern "C" function under its placeholder name because PlayerBehaviorDarkSpin.cpp and
 * PlayerController.cpp call it by that name. */
extern "C" void fn_8007684C(UnkHandle_800ABCE8 *handle) {
    handle->m_ptr.reset();
}

namespace Player {
namespace Behavior {

void ElectricCircuit::fn_802EB454(int) {
    m_player->field_0xA8.Reset(0xA);
    m_player->field_0xA8.Reset(0x31);
    m_player->field_0xA8.Reset(0x34);
    m_player->field_0xA8.Reset(0x38);
    fn_8007684C(&m_handle);
    float zeroRad = DegreesToRadians(0.0f);
    m_player->m_rotation.x = zeroRad;
    m_player->m_rotation.z = zeroRad;
    fn_800A2A78(m_player->field_0x23C);
    fn_8034DF48(5, -2);
}

void ElectricCircuit::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 7:
        if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x17) &&
            !fn_8006CD78(m_player->field_0xA8.field_0x0, 0x18)) {
            if (m_player->fn_80079770()) {
                m_player->field_0x22C->fn_800A7F14(InitializeArgs(0x1F));
            } else {
                fn_800B7D48(m_player, 10);
                fn_80079028(m_player.get(), 2.0f);
            }
        }
        command->m_flags |= 2;
        break;
    }
}

void ElectricCircuit::Update(float dt) {
    switch (m_state) {
    case 0:
        m_state = 1;
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x722F, 0, 0);
        break;
    case 1:
        if (!fn_80076390(dt)) {
            m_state = 2;
        } else {
            fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x7230, 0, this, 2, 0, 5);
        }
        break;
    case 2: {
        Fn8040Vector3 dir;
        dir = fn_8040CEE8(m_player->field_0x18);
        m_player->field_0x22C->fn_800A7F14(InitializeArgsJump(dir));
        float speed = fn_8040CF50(m_player->field_0x18);
        if (speed != 0.0f) {
            ScaleVector(&m_player->field_0x18, s_exitSpeed / speed);
        }
        break;
    }
    }
}

} // namespace Behavior
} // namespace Player

/* Likely UnkHandle_800ABCE8's inline validity test (USA (GUPE8P) 0x8007646C); defined here as a
 * global extern "C" function under its placeholder name because PlayerBehaviorDarkSpin.cpp calls
 * it by that name. */
extern "C" bool fn_8007646C(const UnkHandle_800ABCE8 *handle) {
    return handle->m_ptr.get() != 0;
}

namespace Player {
namespace Behavior {

bool ElectricCircuit::fn_80076390(float dt) {
    m_speed += 0.05f * (s_maxSpeed - m_speed);
    if (fn_8007646C(&m_handle) && fn_800ABB14(&m_handle, dt * m_speed)) {
        fn_80076318(dt);
    } else {
        return false;
    }
    if (!fn_8000A950(dt)) {
        m_player->field_0x18 = (m_player->m_position - m_player->field_0xD0) * (1.0f / dt);
    }
    return true;
}

void ElectricCircuit::fn_80076318(float) {
    Fn8040Vector3 pos;
    fn_800ABAE8(&m_handle, &pos, &m_forward, &m_up);
    m_player->m_position = pos;
    m_player->m_rotation = fn_8040F364(m_forward, m_up);
}

void ElectricCircuit::fn_80076CA4() {}

Behavior *ElectricCircuit::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new ElectricCircuit(player);
}

void ElectricCircuit::fn_800762C8(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AF420 = {
    &Player::Behavior::ElectricCircuit::Create,
    &Player::Behavior::ElectricCircuit::fn_800762C8,
    0,
};
