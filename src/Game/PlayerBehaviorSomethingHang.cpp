/* Player::Behavior::SomethingHang (class name from RTTI): player hang-on-object behaviour. File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorSomethingHang.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

static const char *s_name = "SomethingHang";

/* Matching workaround: UnkStartupFloat_800E2570 emits the dynamic startup initializers into .sbss
 * (USA (GUPE8P) 0x805EE4A8/0x805EE4AC), __sinit_PlayerBehaviorSomethingHang_cpp (0x8008EBA0) and
 * .ctors (0x804A9CD0); plain static const float initializers fold into .sdata2 and omit those
 * sections. Revisit when the original startup float initializer expression is identified. */
static const UnkStartupFloat_800E2570 s_hangOffsetY(6.0f);
static const UnkStartupFloat_800E2570 s_hangOffsetZ(0.5f);

SomethingHang::SomethingHang(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0xF) {}

SomethingHang::~SomethingHang() {}

bool SomethingHang::fn_802EB530(int, const InitializeArgs &) {
    if (m_player->field_0x9C > 0.0f) {
        return false;
    }
    return !fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E);
}

void SomethingHang::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsSomethingHang &hangArgs =
        static_cast<const InitializeArgsSomethingHang &>(args);
    m_target = hangArgs.m_target;
    m_position = hangArgs.m_position;
    m_angles = hangArgs.m_angles;
    m_blendTimer = 0.1f;
    m_flags = hangArgs.m_flags;
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x34);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0xB);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 2);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x38);
    m_player->field_0x230->fn_8006CB7C(0xE, 2.0f);
    fn_8040CE60(&m_player->field_0x18);
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> target = m_target.lock();
        target->fn_801DC980(new RideCommand(m_player, &m_player->m_position));
    }
}

void SomethingHang::fn_802EB454(int nextId) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x34);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0xB);
    m_player->field_0xA0.Reset(1);
    m_player->field_0xA0.Reset(7);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x38);
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> target = m_target.lock();
        switch (nextId) {
        case 0x1E:
        case 0x1F:
            target->fn_801DC980(new CancelCommand(m_player->field_0x260));
            break;
        }
        target->fn_801DC980(new LeaveCommand(m_player, m_player->m_position));
    }
    m_player->field_0x9C = 0.25f;
}

void SomethingHang::fn_80072420(CharCommand *command) {
    if (m_target.expired()) {
        return;
    }
    switch (command->m_type) {
    case 1: {
        boost::shared_ptr<CharInfo> target = m_target.lock();
        if (target) {
            target->fn_801DC980(new AccelerateInputCommand(
                static_cast<AccelerateInputCommand *>(command)->m_vector, 4));
        }
        break;
    }
    case 0x106:
        if ((m_flags & 4) == 0) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
            command->m_flags |= 2;
        }
        break;
    case 0x112: {
        TouchHangCommand *hangCmd = static_cast<TouchHangCommand *>(command);
        if (m_target.lock() != hangCmd->m_target.lock()) {
            m_target = hangCmd->m_target;
        }
        m_position = hangCmd->field_0x1C;
        m_angles = hangCmd->field_0x20;
        m_flags = hangCmd->field_0x24;
        command->m_flags |= 2;
        break;
    }
    }
}

void SomethingHang::Update(float dt) {
    if (m_target.expired()) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }
    if ((m_flags & 1) != 0) {
        m_player->field_0xA0.Set(1);
    }
    if ((m_flags & 2) != 0) {
        m_player->field_0xA0.Set(7);
    }
    if (m_blendTimer > 0.0f) {
        m_blendTimer -= dt;
        if (m_blendTimer <= 0.0f) {
            m_blendTimer = 0.0f;
            boost::shared_ptr<CharInfo> target = m_target.lock();
            target->fn_801DC980(new UseCommand(m_player->field_0x260));
        }
    }
    fn_8008E16C(dt);
    if (!fn_8000A950(dt)) {
        m_player->field_0x18 = (m_player->m_position - m_player->field_0xD0) * (1.0f / dt);
    }
}

Fn8040Vector3 SomethingHang::fn_8008E2C8() const {
    Fn8040Matrix34 matrix;
    fn_8040C148(&matrix, &lbl_805E0720);
    fn_8040B848(&matrix, m_angles->y);
    fn_8040B884(&matrix, m_angles->x);
    fn_8040B80C(&matrix, m_angles->z);
    return matrix * Fn8040Vector3(0.0f, s_hangOffsetY.value, -s_hangOffsetZ.value);
}

void SomethingHang::fn_8008E16C(float dt) {
    Fn8040Vector3 targetPos = *m_position - fn_8008E2C8();
    if (m_blendTimer == 0.0f) {
        m_player->m_position = targetPos;
        m_player->m_rotation = *m_angles;
    } else {
        float ratio = dt / m_blendTimer;
        UnkRotation3 currentRot = m_player->m_rotation;
        float t = ratio < 1.0f ? ratio : 1.0f;
        AddVector(&m_player->m_position, (targetPos - m_player->m_position) * t);
        m_player->m_rotation = fn_8040F16C(&currentRot, m_angles, 2, t);
    }
}

Behavior *SomethingHang::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new SomethingHang(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_8008E120(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0D60 = {
    Player::Behavior::SomethingHang::Create, fn_8008E120, 0};
