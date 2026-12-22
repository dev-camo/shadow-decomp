/* Player::Behavior::ChaosControl (class name from RTTI): Chaos Control behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorChaosControl.h"
#include "Game/ActStageController.h"
#include "Game/CharCommand.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"

namespace {

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * expression that places this speed target (900.0f) in .sbss and initializes it in
 * __sinit_PlayerBehaviorChaosControl_cpp (USA (GUPE8P) 0x8007C99C / 0x805EE3A4). Plain float
 * constants fold into .sdata2 and drop the .ctors initializer. Revisit when the original runtime
 * initializer is identified. */
const float s_maxSpeed = UnkStartupFloat_800E2570(900.0f).value;

} // namespace

extern "C" void fn_8007C810(CharCommand *command) {
    switch (command->m_type) {
    case 0x2:
    case 0x3:
    case 0x4:
    case 0x5:
    case 0x6:
    case 0x101:
    case 0x10B:
    case 0x10D:
    case 0x111:
    case 0x112:
    case 0x121:
    case 0x122:
    case 0x129:
    case 0x12A:
    case 0x12B:
    case 0x12C:
    case 0x12E:
    case 0x131:
    case 0x134:
        command->m_flags |= 2;
        break;
    }
}

namespace Player {
namespace Behavior {

static const char *s_name = "ChaosControl";

ChaosControl::ChaosControl(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0x1D) {}

ChaosControl::~ChaosControl() {}

bool ChaosControl::fn_802EB530(int previousId, const InitializeArgs &) {
    if (previousId == 0x1D || fn_8006CD78(m_player->field_0xA8.field_0x0, 0x15)) {
        return false;
    }
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x34)) {
        m_flags.Clear();
        if (lbl_8057D6A0.field_0xA8.field_0x8 != 0) {
            m_flags.Set(3);
            return true;
        }
        if (fn_800ABC68(&m_handle, m_player)) {
            Fn8040Vector3 pos;
            fn_800ABAE8(&m_handle, &pos, 0, 0);
            if (fn_80097050(&pos)) {
                return true;
            }
        }
    }
    m_player->field_0x240->fn_80305CA8(0x1B);
    return false;
}

void ChaosControl::fn_802EB4B8(int, const InitializeArgs &) {
    m_player->field_0xA8.Set(0x38);
    m_player->field_0xA8.Reset(2);
    m_player->field_0xA8.Set(0x14);
    fn_8007939C(m_player.get(), true);
    fn_802039E0(&lbl_8057D6A0.field_0xA8, true);
    m_player->field_0x230->fn_8006CB7C(0x25, 0.0f);
    fn_8007B470(&m_player->field_0x74,
                MotionEventCallback(boost::bind(&ChaosControl::fn_8007BA24, this, _1)));
    fn_8040CE60(&m_player->field_0x18);
    m_speed = 0.0f;
    m_timer = 0.0f;
    if (m_flags.Test(3)) {
        m_state = 4;
        fn_801D3888(2);
    } else {
        fn_800ABAA4(&m_handle, true);
        m_state = 0;
        fn_801D3888(1);
    }
    fn_800A2D7C(m_player->field_0x23C, 1);
    fn_80078F2C(m_player.get(), m_player->field_0x54, true);
}

void ChaosControl::fn_802EB454(int) {
    m_player->field_0xA8.Reset(0x38);
    m_player->field_0xA8.Reset(0x14);
    fn_8007939C(m_player.get(), false);
    fn_802039E0(&lbl_8057D6A0.field_0xA8, false);
    fn_8007AFE8(&m_player->field_0x74);
    m_player->field_0xA8.Reset(0x35);
    fn_8007792C(m_player->field_0x234);
    fn_8034DB60(m_effect);
    if (m_flags.Test(3)) {
        fn_800A2A08(m_player->field_0x23C);
    } else {
        fn_800A2A30(m_player->field_0x23C);
    }
    fn_80078F2C(m_player.get(), m_player->field_0x54, false);
}

void ChaosControl::fn_80072420(CharCommand *command) {
    fn_8007C810(command);
    if ((command->m_flags & 2) == 0) {
        switch (command->m_type) {
        case 0x106:
            m_flags.Set(1);
            command->m_flags |= 2;
            break;
        }
    }
}

void ChaosControl::Update(float dt) {
    if (!m_flags.Test(3) && fn_800ABB48(&m_handle) != 5) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }
    UnkManager_80079808 *mgr = UnkManager_80079808::Instance();
    switch (m_state) {
    case 0:
        m_state = 1;
        break;
    case 1:
        if (m_flags.Test(2)) {
            m_player->field_0xA8.Set(0x35);
            fn_80077950(m_player->field_0x234, 0xB);
            fn_800A2A54(m_player->field_0x23C);
            m_effect = fn_8034DEE4(8, m_player->field_0x54);
            m_state = 2;
        }
        break;
    case 2: {
        m_timer += dt;
        int drain = static_cast<int>(dt * fn_8016F1C0(&mgr->field_0x70C) / 4.5f);
        if (drain <= 0) {
            drain = 1;
        }
        fn_8016F0CC(&mgr->field_0x70C, 0, -drain);
        if (mgr->field_0x70C.field_0x0[0][0] <= 0.0f) {
            m_flags.Set(1);
        }
        m_speed += 0.03f * (s_maxSpeed - m_speed);
        if (!fn_8007646C(&m_handle) || !fn_800ABB14(&m_handle, dt * m_speed)) {
            m_state = 3;
        }
        break;
    }
    case 3:
        m_player->field_0x240->fn_80305CA8(0x1C);
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        fn_8034DB60(m_effect);
        break;
    case 4:
        /* Matching workaround: calls m_player.operator->() explicitly instead of m_player.get() so
         * the out-of-line boost::shared_ptr<PlayerBase>::operator->() call before fn_80079698
         * matches USA (GUPE8P) 0x8007BCE4 (.get() inlines to lwz). Revisit if fn_80079698 becomes
         * a member function on PlayerBase. */
        AddVector(&m_player->field_0x24, fn_80079698(m_player.operator->()) * 12.5f);
        if (m_flags.Test(2)) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
            return;
        }
        break;
    }
    if (m_flags.Test(3)) {
        fn_80079720(m_player.get());
        fn_8009728C(m_player, 0);
        return;
    }
    if (m_player->field_0xA4.Test(6)) {
        m_flags.Reset(0);
    }
    if (m_player->field_0xA4.Test(5)) {
        m_flags.Set(0);
    }
    if (m_player->field_0xA4.Test(7)) {
        m_state = 3;
    } else if (m_flags.Test(1)) {
        if (m_flags.Test(0) || m_timer <= 2.0f) {
            m_flags.Reset(1);
        } else {
            m_state = 3;
        }
    }
    fn_8007B9AC(dt);
    if (!fn_8000A950(dt)) {
        m_player->field_0x18 = (m_player->m_position - m_player->field_0xD0) * (1.0f / dt);
    }
    fn_8009339C(m_player, &m_player->field_0xF4);
}

void ChaosControl::fn_8007BA24(MotionEventArgs &event) {
    if (event.field_0x0 == 0x5000) {
        m_flags.Set(2);
    }
}

void ChaosControl::fn_8007B9AC(float) {
    Fn8040Vector3 pos;
    Fn8040Vector3 forward;
    Fn8040Vector3 up;
    fn_800ABAE8(&m_handle, &pos, &forward, &up);
    m_player->m_position = pos;
    m_player->m_rotation = fn_8040F364(forward, up);
}

void ChaosControl::fn_80076CA4() {}

Behavior *ChaosControl::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new ChaosControl(player);
}

void ChaosControl::fn_8007B95C(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AF9CC = {
    Player::Behavior::ChaosControl::Create, Player::Behavior::ChaosControl::fn_8007B95C, 0};
