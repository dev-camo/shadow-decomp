/* Player::Behavior::LineHang (class name from RTTI): LineHang behaviour. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorLineHang.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/UnkObject_80169BB0.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_802285A0.h"
#include "Game/fn_8040_vector_types.h"

namespace {

/* Hang offset floats (names inferred).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * expression that places these four floats in .sbss (USA (GUPE8P) 0x805EE468..0x805EE478) and
 * initializes them at startup (0x8008BC38). Revisit if the original constant wrapper is
 * identified. */
const float s_mode0UpOffset = UnkStartupFloat_800E2570(6.0f).value;
const float s_mode0ForwardOffset = UnkStartupFloat_800E2570(0.5f).value;
const float s_mode1UpOffset = UnkStartupFloat_800E2570(4.0f).value;
const float s_mode1ForwardOffset = UnkStartupFloat_800E2570(0.0f).value;

} // namespace

namespace Player {
namespace Behavior {

static const char *s_name = "LineHang";

LineHang::LineHang(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0xE) {}

LineHang::~LineHang() {}

bool LineHang::fn_802EB530(int, const InitializeArgs &args) {
    const InitializeArgsLineHang &hangArgs = static_cast<const InitializeArgsLineHang &>(args);
    if (m_player->field_0x9C > 0.0f) {
        return false;
    }
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E)) {
        return false;
    }
    boost::shared_ptr<UnkSegment_80020A20> seg = hangArgs.m_line.lock();
    if (!fn_8040FB88(seg.get(), &m_player->m_position)) {
        return false;
    }
    int mode = fn_8008ABC8(hangArgs.m_line);
    Fn8040Vector3 closest(fn_8040FC3C(seg.get(), &m_player->m_position));
    if (mode == 0) {
        if (fn_8040CF90(closest - m_player->m_position, m_player->field_0xE8) > 0.0f) {
            return true;
        }
    } else {
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
            return false;
        }
        Fn8040Vector3 forward(fn_800796DC(m_player.get()));
        if (fn_8040CF90(closest - (m_player->m_position + forward * -1.0f), forward) < 0.0f) {
            UnkPlayerRecord_80078CEC *rec = fn_80078CEC(m_player.get(), 1);
            if (fn_8040CF90(closest - (rec->field_0xC + forward * -1.0f), forward) < 0.0f) {
                return false;
            }
        }
        return true;
    }
    return false;
}

void LineHang::fn_802EB4B8(int previousId, const InitializeArgs &args) {
    const InitializeArgsLineHang &hangArgs = static_cast<const InitializeArgsLineHang &>(args);
    m_flags.Clear();
    m_charInfo = hangArgs.m_charInfo;
    m_line = hangArgs.m_line;
    boost::shared_ptr<UnkSegment_80020A20> seg = m_line.lock();
    m_player->field_0xA8.Set(0x34);
    m_player->field_0xA8.Set(0xB);
    m_player->field_0xA8.Set(0xC);
    m_player->field_0xA8.Reset(2);
    m_player->field_0xA8.Reset(0xF);
    m_player->field_0xA0.Set(1);
    m_player->field_0xA0.Set(7);
    m_mode = fn_8008ABC8(m_line);
    if (m_mode == 0) {
        m_player->field_0x230->fn_8006CB7C(0xE, 2.0f);
    } else {
        m_player->field_0x230->fn_8006CB7C(0xF, 2.0f);
        m_player->field_0xA8.Set(0x3A);
    }
    fn_8040CE60(&m_player->field_0x18);
    if (previousId == 0x18) {
        fn_8008ACCC();
    }
    m_gravity = m_player->field_0xF4;
    if (!m_charInfo.expired()) {
        boost::shared_ptr<CharInfo> target = m_charInfo.lock();
        target->fn_801DC980(new RideCommand(m_player, &m_player->m_position));
    }
    m_blendTimer = 0.1f;
    fn_8008A838();
    m_player->field_0x240->fn_80305CA8(0x14);
    fn_8034DF48(0xA, m_player->field_0x54);
}

void LineHang::fn_802EB454(int) {
    m_player->field_0xA0.Reset(1);
    m_player->field_0xA0.Reset(7);
    m_player->field_0xA8.Reset(0x34);
    m_player->field_0xA8.Reset(0xB);
    m_player->field_0xA8.Reset(0xC);
    m_player->field_0xA8.Reset(0x3A);
    m_player->field_0xA8.Reset(0x39);
    if (!m_charInfo.expired()) {
        boost::shared_ptr<CharInfo> target = m_charInfo.lock();
        target->fn_801DC980(new LeaveCommand(m_player, m_player->m_position));
    }
    m_player->field_0x9C = 0.5f;
}

void LineHang::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 1:
        if (!m_charInfo.expired()) {
            boost::shared_ptr<CharInfo> target = m_charInfo.lock();
            if (target.get() != 0) {
                AccelerateInputCommand *accelCmd = static_cast<AccelerateInputCommand *>(command);
                target->fn_801DC980(new AccelerateInputCommand(accelCmd->m_vector, 4));
            }
        }
        break;
    case 6: {
        AccelerateCommand *accelCmd = static_cast<AccelerateCommand *>(command);
        if (accelCmd->m_acceleration.x * accelCmd->m_acceleration.x +
                accelCmd->m_acceleration.y * accelCmd->m_acceleration.y +
                accelCmd->m_acceleration.z * accelCmd->m_acceleration.z <
            0.0001f) {
            m_gravity = m_player->field_0xE8;
        } else {
            m_gravity = fn_80016284(fn_8040CEE8(accelCmd->m_acceleration));
        }
        command->m_flags |= 2;
        break;
    }
    case 0x104:
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0xF)) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(0x18));
            command->m_flags |= 2;
        }
        break;
    case 0x106:
        switch (m_mode) {
        case 1:
            m_flags.Set(2);
            break;
        default:
            if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0xF)) {
                m_player->field_0x22C->fn_800A7F14(InitializeArgs(0x18));
            } else {
                m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
            }
            break;
        }
        command->m_flags |= 2;
        break;
    case 0x107:
        m_flags.Reset(2);
        break;
    case 0x111: {
        TouchLineCommand *touchCmd = static_cast<TouchLineCommand *>(command);
        if (m_charInfo.lock() == touchCmd->m_charInfo.lock()) {
            m_line = touchCmd->m_line;
        }
        command->m_flags |= 2;
        break;
    }
    case 0x122: {
        StreamCommand *streamCmd = static_cast<StreamCommand *>(command);
        if (streamCmd->m_arg0 != 0) {
            fn_8008ACCC();
        } else {
            fn_8008AC84();
        }
        command->m_flags |= 2;
        break;
    }
    }
}

void LineHang::Update(float dt) {
    fn_8008A838();
    switch (m_mode) {
    case 0:
        fn_8008AF08(dt);
        break;
    case 1:
        fn_8008AD14(dt);
        break;
    }
    if (!fn_8000A950(dt)) {
        m_player->field_0x18 = (m_player->m_position - m_player->field_0xD0) * (1.0f / dt);
    }
}

void LineHang::fn_8008AF08(float dt) {
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0xF)) {
        m_player->field_0xF4 = m_gravity;
        if (m_player->field_0x230->fn_800AA7B0() != 0x28) {
            m_player->field_0x230->fn_8006CB7C(0x28, 10.0f);
        }
    } else {
        if (m_player->field_0x230->fn_800AA7B0() != 0xE) {
            m_player->field_0x230->fn_8006CB7C(0xE, 10.0f);
        }
    }
    fn_8009339C(m_player, &m_player->field_0xF4);
    fn_8008A65C(dt);
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0xF) &&
        fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B) &&
        fn_8040CF2C(m_player->field_0xB8) > 0.25f) {
        switch (fn_80093C60(m_player, &m_player->field_0xB8)) {
        case 1:
            m_player->field_0x230->fn_800AA7B8(1.0f);
            break;
        case 2:
            m_player->field_0x230->fn_800AA7B8(-1.0f);
            break;
        }
    }
}

void LineHang::fn_8008AD14(float dt) {
    fn_8008A65C(dt);
    if ((fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B) &&
         fn_8040CF2C(m_player->field_0xB8) > 0.25f) ||
        m_flags.Test(2)) {
        Fn8040Vector3 inputDir(fn_80093FC0(m_player));
        /* Original computes the dot product and discards the result (USA (GUPE8P) 0x8008ADA0). */
        fn_8040CF90(m_player->field_0xB8, inputDir);
        if (m_player->field_0xB8.z < -0.5f) {
            m_player->field_0x230->fn_800AA7B8(1.0f);
        } else if (m_player->field_0xB8.z > 0.5f || m_flags.Test(2)) {
            if (m_flags.Test(0) && m_flags.Test(1)) {
                m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
            } else {
                m_player->field_0x230->fn_800AA7B8(-1.0f);
                m_flags.Reset(1);
                if (!m_flags.Test(0)) {
                    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x3007, 0, this, 2,
                                0, 5);
                }
            }
        }
        if (fn_8000A980(m_player->field_0xB8.x) > 0.5f) {
            m_player->m_rotation.y -= 4.5f * dt * m_player->field_0xB8.x;
        }
    } else if (m_flags.Test(0)) {
        m_flags.Set(1);
    }
}

void LineHang::fn_8008ACCC() {
    m_player->field_0xA8.Set(0x39);
    m_player->field_0xA8.Set(0xF);
}

void LineHang::fn_8008AC84() {
    m_player->field_0xA8.Reset(0x39);
    m_player->field_0xA8.Reset(0xF);
}

int LineHang::fn_8008ABC8(const boost::weak_ptr<UnkSegment_80020A20> &line) {
    boost::shared_ptr<UnkSegment_80020A20> seg = line.lock();
    if (seg.get() != 0) {
        Fn8040Vector3 dir(fn_8040CEE8(seg->start - seg->end));
        if (fn_8000A980(fn_8040CF90(dir, m_player->field_0xE8)) > 0.5f) {
            return 1;
        }
    }
    return 0;
}

void LineHang::fn_8008A838() {
    boost::shared_ptr<UnkSegment_80020A20> seg = m_line.lock();
    if (seg.get() != 0) {
        Fn8040Vector3 targetPos(m_player->m_position + fn_8008A75C());
        m_anchorPos = fn_8040FC3C(seg.get(), &targetPos);
        Fn8040Vector3 endPt;
        if (fn_8040CF90(seg->start - seg->end, m_player->field_0x1C8) >= 0.0f) {
            endPt = seg->end;
        } else {
            endPt = seg->start;
        }
        if (fn_8040D180(m_anchorPos, endPt) < 0.01f) {
            m_flags.Set(0);
        } else {
            m_flags.Reset(0);
        }
        if (m_mode == 0) {
            Fn8040Vector3 lineDir(seg->end - seg->start);
            Fn8040Vector3 side(fn_8040CEE8(fn_8040CFB8(lineDir, m_player->field_0xF4)));
            if (fn_8040CF90(side, fn_800796DC(m_player.get())) < 0.0f) {
                side = fn_80016284(side);
            }
            m_facing = side;
        } else {
            m_facing = fn_800796DC(m_player.get());
        }
    }
}

Fn8040Vector3 LineHang::fn_8008A75C() {
    /* Matching workaround: calls m_player.operator->() instead of m_player.get() because the
     * original calls shared_ptr<PlayerBase>::operator->() (USA (GUPE8P) 0x8008A784, 0x8008A7D8)
     * as a member call on m_player (m_player->fn_800796DC()); m_player.get() emits an extra
     * out-of-line shared_ptr<PlayerBase>::get() copy. Revisit if fn_800796DC becomes a
     * PlayerBase member. */
    if (m_mode == 0) {
        return m_player->field_0x17C * s_mode0UpOffset +
               fn_800796DC(m_player.operator->()) * s_mode0ForwardOffset;
    }
    return m_player->field_0x17C * s_mode1UpOffset +
           fn_800796DC(m_player.operator->()) * s_mode1ForwardOffset;
}

void LineHang::fn_8008A65C(float dt) {
    Fn8040Vector3 targetPos;
    targetPos = m_anchorPos - fn_8008A75C();
    if (m_blendTimer <= 0.0f) {
        m_blendTimer = 0.0f;
        m_player->m_position = targetPos;
    } else {
        float ratio = dt / m_blendTimer;
        ratio = fn_800704AC(ratio, 1.0f);
        AddVector(&m_player->m_position, (targetPos - m_player->m_position) * ratio);
        m_blendTimer -= dt;
    }
    fn_80093BA0(m_player, m_facing, 6.5f * dt);
}

void LineHang::fn_80076CA4() {}

Behavior *LineHang::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new LineHang(player);
}

void LineHang::fn_8008A60C(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0944 = {
    Player::Behavior::LineHang::Create, Player::Behavior::LineHang::fn_8008A60C, 0};
