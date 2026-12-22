/* Player::Behavior::ChaosBlast (class name from RTTI): Chaos Blast behaviour. File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorChaosBlast.h"
#include "Game/PlayerBehaviorChaosControl.h"
#include "Game/ActStageController.h"
#include "Game/EffectElement.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkManager_80079808.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "boost/bind.hpp"
#include <cmath>

namespace {

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * expression that places these blast-radius bounds (10.0f and 200.0f) in .sbss and initializes
 * them in __sinit_PlayerBehaviorChaosBlast_cpp (USA (GUPE8P) 0x8007B948 / 0x805EE38C-0x805EE390).
 * Plain float constants fold into .sdata2 and drop the .ctors initializer. Revisit when the
 * original runtime initializer is identified. */
const float s_minRadius = UnkStartupFloat_800E2570(10.0f).value;
const float s_maxRadius = UnkStartupFloat_800E2570(200.0f).value;

} // namespace

namespace Player {
namespace Behavior {

/* Matching workaround: local stand-in for the out-of-line float wrapper around pow at USA (GUPE8P)
 * 0x8007AF10, which is probably the compiler's out-of-line copy of std::pow(float, float). This
 * project's <cmath> defines std::pow(float, float) to call ::pow directly and inlines it into
 * Update; revisit if <cmath>'s float overloads or inline-level nesting are updated to emit
 * pow__3stdFff out of line without affecting existing callers. */
static inline float fn_8007AF10(float base, float exponent) {
    return std::pow(base, exponent);
}

static const char *s_name = "ChaosBlast";

ChaosBlast::ChaosBlast(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0x1C) {}

ChaosBlast::~ChaosBlast() {}

bool ChaosBlast::fn_802EB530(int, const InitializeArgs &) {
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x34)) {
        return true;
    }
    m_player->field_0x240->fn_80305CA8(0x1B);
    return false;
}

extern "C" inline UnkMotionEventCallback_8007A390 *
fn_8007B470(UnkMotionEventCallback_8007A390 *callback, const MotionEventCallback &value) {
    callback->m_callback = value;
    return callback;
}

void ChaosBlast::fn_802EB4B8(int, const InitializeArgs &) {
    m_player->field_0xA8.Reset(2);
    m_player->field_0xA8.Set(0x16);
    fn_8007939C(m_player.get(), true);
    m_player->field_0x230->fn_8006CB7C(0x24, 0.0f);
    fn_8007B470(&m_player->field_0x74,
                MotionEventCallback(boost::bind(&ChaosBlast::fn_8007ACA8, this, _1)));
    fn_800A2D7C(m_player->field_0x23C, 0);
    fn_8040CE60(&m_player->field_0x18);
    m_state = 0;
    m_flags.Clear();
    fn_801D3888(0);
    fn_8034DE74(7, m_player->field_0x54, 3.0f);
    fn_80078F2C(m_player.get(), m_player->field_0x54, true);
}

extern "C" inline UnkMotionEventCallback_8007A390 *
fn_8007AFE8(UnkMotionEventCallback_8007A390 *callback) {
    callback->m_callback.clear();
    return callback;
}

void ChaosBlast::fn_802EB454(int) {
    m_player->field_0xA8.Reset(0x16);
    fn_8007939C(m_player.get(), false);
    m_player->field_0xA8.Reset(0x35);
    fn_8007792C(m_player->field_0x234);
    fn_8007AFE8(&m_player->field_0x74);
    fn_8000D534(UnkManager_80009548::Instance(), 0);
    fn_801D3838(0);
    fn_80078F2C(m_player.get(), m_player->field_0x54, false);
}

void ChaosBlast::fn_80072420(CharCommand *command) {
    fn_8007C810(command);
}

void ChaosBlast::Update(float dt) {
    switch (m_state) {
    case 0:
        fn_800A27D4(m_player->field_0x23C, &m_player->m_position, &m_player->field_0x18, 0x25);
        m_state = 1;
        break;
    case 1:
        if (m_flags.Test(0)) {
            fn_8040CE60(&m_player->field_0x18);
            fn_800A27D4(m_player->field_0x23C, &m_player->m_position, &m_player->field_0x18, 0x45);
            m_player->field_0xA8.Set(0x35);
            fn_80077950(m_player->field_0x234, 0xA);
            m_radius = s_minRadius;
            m_timer = 0.0f;
            fn_8000D664(UnkManager_80009548::Instance(), 0, -1.0f, 2.0f, 15.0f);
            fn_8016F0CC(&UnkManager_80079808::Instance()->field_0x70C, 1, -10000);
            m_state = 2;
        } else {
            /* Matching workaround: calls m_player.operator->() explicitly instead of
             * m_player.get() so the out-of-line boost::shared_ptr<PlayerBase>::operator->() call
             * before fn_80079698 matches USA (GUPE8P) 0x8007ADFC (.get() inlines to lwz). Revisit
             * if fn_80079698 becomes a member function on PlayerBase. */
            AddVector(&m_player->field_0x24, fn_80079698(m_player.operator->()) * 12.5f);
        }
        break;
    case 2:
        m_timer += dt;
        if (m_timer >= 1.5f) {
            m_timer = 1.5f;
        }
        {
            float t = fn_8007AF10(m_timer / 1.5f, 0.75f);
            m_radius = t * (s_maxRadius - s_minRadius) + s_minRadius;
        }
        fn_80077908(m_player->field_0x234, m_radius);
        break;
    case 3:
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }
    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);
    if (fn_800A9E1C(m_player)) {
        m_state = 3;
    }
}

void ChaosBlast::fn_8007ACA8(MotionEventArgs &event) {
    if (event.field_0x0 == 0x5000) {
        m_flags.Set(0);
    }
}

Behavior *ChaosBlast::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new ChaosBlast(player);
}

void ChaosBlast::fn_8007AC5C(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AF894 = {
    Player::Behavior::ChaosBlast::Create, Player::Behavior::ChaosBlast::fn_8007AC5C, 0};
