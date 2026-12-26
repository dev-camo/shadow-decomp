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
#include "Game/GameState.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Launch";

Launch::Launch(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x17) {}

Launch::~Launch() {}

bool Launch::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Launch::Initialize(int, const InitializeArgs &args) {
    const InitializeArgsLaunch &launchArgs = static_cast<const InitializeArgsLaunch &>(args);
    m_flags.Clear();
    m_launchDir = m_player->field_0x18.Normalized();
    if ((launchArgs.field_0x8 & 0x1) != 0) {
        m_flags.Set(0);
    }
    if ((launchArgs.field_0x8 & 0x2) != 0) {
        m_player->m_status.Set(PlayerStatus::AimWithBody);
    }
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    if (m_flags.Test(0)) {
        m_player->field_0x230->fn_8006CB7C(0xC, 0.0f);
        m_player->m_abilities.Set(PlayerAbility::HomingAttack);
        m_player->m_abilities.Set(PlayerAbility::Attack);
        m_player->m_status.Set(PlayerStatus::BehaviorAttack);
        fn_80077950(m_player->field_0x234, 4);
    } else {
        m_player->m_abilities.Set(PlayerAbility::UseWeapon);
        m_player->field_0x230->fn_8006CB7C(0x26, 0.0f);
        if (m_player->field_0x54 != -1 && !g_gameState.currentStage.isTwoPlayer) {
            fn_800A2854(m_player->field_0x23C, 1, 0x5C);
        }
    }
}

void Launch::fn_802EB454(int nextId) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::AimWithBody);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->field_0x230->fn_800AA700(false);
    if (m_flags.Test(0)) {
        if (nextId != 2) {
            m_player->m_abilities.Reset(PlayerAbility::HomingAttack);
        }
        m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
        fn_8007792C(m_player->field_0x234);
    }
}

void Launch::fn_80072420(CharCommand *) {}

void Launch::Update(float dt) {
    m_player->field_0x24 += m_player->field_0xB8 * 220.0f;
    m_player->fn_80079720();
    fn_8009728C(m_player, 0);
    if (m_player->m_touchFlags.Test(PlayerTouch::LaunchContinue)) {
        m_player->m_status.Set(PlayerStatus::AimWithBody);
    } else {
        float dot = Dot(m_player->field_0x18.Normalized(), m_launchDir);
        if (dot <= std::cos(DegreesToRadians(45.0f))) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
            return;
        }
        if (m_player->m_status.Test(PlayerStatus::OnGround)) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(3));
            return;
        }
    }

    if (m_player->field_0x230->fn_800AA640()) {
        m_player->field_0x230->fn_800AA700(true);
    }

    if (m_flags.Test(0)) {
        if (m_player->m_status.Test(PlayerStatus::HasInput)) {
            fn_80093AF8(m_player, 12.0f * dt);
        }
    } else {
        Vector3 forward(m_player->field_0x18.Normalized());
        Vector3 up(m_player->fn_80079698());
        float dot = Dot(up, forward);
        if (dot < -0.998f) {
            up = m_player->fn_800796DC();
        } else if (dot > 0.998f) {
            up = -m_player->fn_800796DC();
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
