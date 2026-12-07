/* Player::Behavior::Launch (class name from RTTI): launch behaviour. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerBehaviorLaunch.h"
#include <cmath>
#include "Game/AngleConversion.h"
#include "Game/EffectElement.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/UnkGlobal_8057D6A0.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Launch";

Launch::Launch(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x17) {}

Launch::~Launch() {}

bool Launch::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Launch::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsLaunch &launchArgs = static_cast<const InitializeArgsLaunch &>(args);
    m_flags.Clear();
    m_launchDir = fn_8040CEE8(m_player->field_0x18);
    if ((launchArgs.field_0x8 & 0x1) != 0) {
        m_flags.Set(0);
    }
    if ((launchArgs.field_0x8 & 0x2) != 0) {
        fn_80076CA8(m_player->field_0xA8.field_0x0, 0x40);
    }
    fn_80076CC8(m_player->field_0xA8.field_0x0, 2);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x38);
    if (m_flags.Test(0)) {
        m_player->field_0x230->fn_8006CB7C(0xC, 0.0f);
        m_player->field_0xA0.Set(2);
        m_player->field_0xA0.Set(6);
        fn_80076CA8(m_player->field_0xA8.field_0x0, 0x35);
        fn_80077950(m_player->field_0x234, 4);
    } else {
        m_player->field_0xA0.Set(7);
        m_player->field_0x230->fn_8006CB7C(0x26, 0.0f);
        if (m_player->field_0x54 != -1 && !lbl_8057D6A0.field_0xA8.field_0xA) {
            fn_800A2854(m_player->field_0x23C, 1, 0x5C);
        }
    }
}

void Launch::fn_802EB454(int nextId) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x38);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x40);
    m_player->field_0xA0.Reset(7);
    m_player->field_0x230->fn_800AA700(false);
    if (m_flags.Test(0)) {
        if (nextId != 2) {
            m_player->field_0xA0.Reset(2);
        }
        fn_80076CC8(m_player->field_0xA8.field_0x0, 0x35);
        fn_8007792C(m_player->field_0x234);
    }
}

void Launch::fn_80072420(CharCommand *) {}

void Launch::Update(float dt) {
    AddVector(&m_player->field_0x24, m_player->field_0xB8 * 220.0f);
    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);
    if (m_player->field_0xA4.Test(8)) {
        fn_80076CA8(m_player->field_0xA8.field_0x0, 0x40);
    } else {
        float dot = fn_8040CF90(fn_8040CEE8(m_player->field_0x18), m_launchDir);
        if (dot <= std::cos(DegreesToRadians(45.0f))) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
            return;
        }
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(3));
            return;
        }
    }

    if (m_player->field_0x230->fn_800AA640()) {
        m_player->field_0x230->fn_800AA700(true);
    }

    if (m_flags.Test(0)) {
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
            fn_80093AF8(m_player, 12.0f * dt);
        }
    } else {
        Fn8040Vector3 forward(fn_8040CEE8(m_player->field_0x18));
        Fn8040Vector3 up(fn_80079698(m_player.get()));
        float dot = fn_8040CF90(up, forward);
        if (dot < -0.998f) {
            up = fn_800796DC(m_player.get());
        } else if (dot > 0.998f) {
            up = fn_80016284(fn_800796DC(m_player.get()));
        }
        UnkRotation3 targetRot = fn_80093D34(m_player, forward, up);
        m_player->m_rotation = fn_8040F16C(&m_player->m_rotation, &targetRot, 2, 12.0f * dt);
    }
}

Behavior *Launch::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Launch(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_800890B4(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B08A0 = {Player::Behavior::Launch::Create,
                                                                   fn_800890B4, 0};
