/* Player::Behavior::Fall (class name from RTTI): player falling behaviour. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorFall.h"
#include "Game/AngleConversion.h"
#include "Game/EffectElement.h"
#include "Game/GroundRecord.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerBehaviorEdgeHang.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/fn_802285A0.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Fall";

/* The two offsets passed to fn_80097EB0 (names inferred from that use; y, then x). */
static const float s_edgeSearchOffsetY = MetersToUnits(0.6f);
static const float s_edgeSearchOffsetX = MetersToUnits(0.3f);

Fall::Fall(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 2) {}

Fall::~Fall() {}

bool Fall::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Fall::Initialize(int previousId, const InitializeArgs &) {
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_abilities.Set(PlayerAbility::LightDash);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_timer = 0.5f;
    switch (previousId) {
    case 9:
        m_player->m_abilities.Set(PlayerAbility::HomingAttack);
        m_player->m_abilities.Set(PlayerAbility::Attack);
        fn_800806D0();
        break;
    case 5:
        m_player->m_abilities.Set(PlayerAbility::Attack);
        m_timer = 0.0f;
        if (!m_player->m_status.Test(PlayerStatus::HoldObject)) {
            m_player->m_abilities.Set(PlayerAbility::HomingAttack);
            fn_800806D0();
        }
        break;
    case 6:
        m_timer = 0.0f;
        fn_800806D0();
        break;
    case 0x1D:
        m_blockCheck = TBlockManage::CreateBlockCheck(&m_player->m_position);
        break;
    }
    if (previousId != 9) {
        m_player->m_motion->fn_8006CB7C(3, 10.0f);
    }
}

void Fall::fn_802EB454(int) {
    fn_80080628();
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_abilities.Reset(PlayerAbility::LightDash);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_abilities.Reset(PlayerAbility::HomingAttack);
}

void Fall::fn_80072420(CharCommand *) {}

void Fall::Update(float dt) {
    m_player->field_0x24 += m_player->m_inputVector * 220.0f;
    if (m_blockCheck.get() == 0 || !TBlockManage::IsCheckLoading(m_blockCheck)) {
        m_blockCheck.reset();
        m_player->UpdatePosition();
        if (m_player->m_status.Test(PlayerStatus::HasInput) &&
            !m_player->m_status.Test(PlayerStatus::ParallelMove)) {
            fn_80093AF8(m_player, 15.0f * dt);
        }
    }
    fn_8009728C(m_player, 0);
    fn_80080784();

    m_timer -= dt;
    if (m_timer <= 0.0f) {
        m_timer = 0.0f;
        Vector3 out0;
        Vector3 out1;
        boost::weak_ptr<CharInfo> target;
        Vector2 offsets(s_edgeSearchOffsetX, s_edgeSearchOffsetY);
        if (fn_80097EB0(&out0, &out1, &target, m_player, &offsets)) {
            m_player->m_executer->fn_800A7F14(InitializeArgsEdgeHang(out0, out1, target));
            return;
        }
    }

    if (!m_effect.expired()) {
        if (m_player->IsHidden()) {
            m_effect.lock()->SetFlags(::Effect::System::ELEMENT_FLAG_8);
        } else {
            m_effect.lock()->ClearFlags(::Effect::System::ELEMENT_FLAG_8);
        }
    }

    GroundRecord *record = m_player->m_ground;
    if (record->isFound && (record->attribute & 1) &&
        Dot(record->normal, m_player->field_0x18) < 0.0f &&
        record->distance < fn_8009325C(m_player)) {
        m_player->m_executer->fn_800A7F14(InitializeArgs(3));
        return;
    }
    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_executer->fn_800A7F14(InitializeArgs(3));
    }
}

void Fall::fn_80080784() {
    UnkMotionRecord_800AAB74 *motion = m_player->m_motion->fn_800AA760(0);
    m_effectMatrix = *motion->field_0x0 *
                     Matrix34::Translation(Vector3(0.0f, -m_player->GetRadius(), 0.0f)) *
                     Matrix34::RotationX(fn_8000AB90(-90.0f));
}

void Fall::fn_800806D0() {
    if (lbl_804F1834[m_player->GetCharacter()].field_0xA) {
        m_player->m_status.Set(PlayerStatus::BehaviorAttack);
        fn_80077950(m_player->m_attack, 4);
        m_effect = fn_800A2814(m_player->m_effect, &m_effectMatrix,
                               lbl_804F1834[m_player->GetCharacter()].field_0x1C);
        fn_80080784();
    }
}

void Fall::fn_80080628() {
    if (lbl_804F1834[m_player->GetCharacter()].field_0xA) {
        m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
        fn_8007792C(m_player->m_attack);
        if (!m_effect.expired()) {
            m_effect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
            m_effect.reset();
        }
    }
}

Behavior *Fall::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Fall(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_800805DC(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFDD0 = {Player::Behavior::Fall::Create,
                                                                   fn_800805DC, 0};
