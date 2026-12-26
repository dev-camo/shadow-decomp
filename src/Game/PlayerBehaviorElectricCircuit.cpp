/* Player::Behavior::ElectricCircuit (class name from RTTI): electric-circuit path-following
 * behaviour. File name inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/PlayerBehaviorElectricCircuit.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/fn_80169BB0.h"
#include "Game/AudioManager.h"
#include "Game/fn_8000A950_near_zero.h"

namespace {

/* The speed that m_speed approaches, and the player's speed after leaving the circuit (names
 * inferred). */
const float s_maxSpeed = MetersToUnits(80.0f);
const float s_exitSpeed = MetersToUnits(25.0f);

} // namespace

namespace Player {
namespace Behavior {

const char *ElectricCircuit::s_name = "ElectricCircuit";

} // namespace Behavior
} // namespace Player

namespace Player {
namespace Behavior {

ElectricCircuit::ElectricCircuit(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::ElectricCircuit) {}

ElectricCircuit::~ElectricCircuit() {}

bool ElectricCircuit::CanInitialize(Type::Id, const InitializeArgs &) {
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

void ElectricCircuit::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsElectricCircuit &ecArgs =
        static_cast<const InitializeArgsElectricCircuit &>(args);
    m_player->DropHeldObject();
    fn_80076A58(&m_handle, ecArgs.field_0x8);
    fn_800ABAA4(&m_handle, ecArgs.field_0x10);
    m_speed = m_player->field_0x18.Length();
    m_up = m_player->GetUp();
    m_player->m_status.Set(PlayerStatus::ElectricCircuit);
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Set(PlayerStatus::NoChaosPower);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_motion->fn_8006CB7C(6, 0.0f);
    fn_800A2AD8(m_player->m_effect);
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

void ElectricCircuit::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::ElectricCircuit);
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Reset(PlayerStatus::NoChaosPower);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    fn_8007684C(&m_handle);
    float zeroRad = DegreesToRadians(0.0f);
    m_player->m_rotation.x = zeroRad;
    m_player->m_rotation.z = zeroRad;
    m_player->m_effect->StopElectric();
    fn_8034DF48(5, -2);
}

void ElectricCircuit::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case 7:
        if (!m_player->m_status.Test(PlayerStatus::Invincible) &&
            !m_player->m_status.Test(PlayerStatus::InvincibleForTime)) {
            if (m_player->IsDamageFatal()) {
                m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Dead));
            } else {
                fn_800B7D48(m_player, 10);
                m_player->SetInvincibleTime(2.0f);
            }
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void ElectricCircuit::Update(float dt) {
    switch (m_state) {
    case 0:
        m_state = 1;
        AudioManager::Instance()->Play(0x722F, 0, 0);
        break;
    case 1:
        if (!fn_80076390(dt)) {
            m_state = 2;
        } else {
            AudioManager::Instance()->Play(0x7230, 0, this, SE_OPTION_RENEW, 0, 5);
        }
        break;
    case 2: {
        Vector3 dir;
        dir = m_player->field_0x18.Normalized();
        m_player->m_executer->ChangeBehavior(InitializeArgsJump(dir));
        float speed = m_player->field_0x18.Length();
        if (speed != 0.0f) {
            m_player->field_0x18 *= s_exitSpeed / speed;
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
        m_player->field_0x18 = (m_player->m_position - m_player->m_previousPosition) * (1.0f / dt);
    }
    return true;
}

void ElectricCircuit::fn_80076318(float) {
    Vector3 pos;
    fn_800ABAE8(&m_handle, &pos, &m_forward, &m_up);
    m_player->m_position = pos;
    m_player->m_rotation = fn_8040F364(m_forward, m_up);
}

void ElectricCircuit::PrintDebug() {}

Behavior *ElectricCircuit::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new ElectricCircuit(player);
}

void ElectricCircuit::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_electricCircuitBehaviorDesc = {ElectricCircuit::Create,
                                                    ElectricCircuit::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
