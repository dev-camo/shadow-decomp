/* Player::Behavior::Fall (class name from RTTI): player falling behaviour. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorFall.h"
#include "Game/AngleConversion.h"
#include "Game/EffectElement.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_802285A0.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Fall";

/* The two offsets passed to fn_80097EB0 (names inferred from that use; y, then x).
 * Matching workaround: UnkStartupFloat_800E2570 produces the dynamic startup float initializers in
 * __sinit_PlayerBehaviorFall_cpp (USA (GUPE8P) 0x8008101C) and the .ctors entry (0x804A9CB4),
 * placing both floats (6.0f and 3.0f) in .sbss (0x805EE3E8/0x805EE3EC) instead of folding them
 * into .sdata2. Revisit when the original startup initializer expression is identified. */
static const float s_edgeSearchOffsetY = UnkStartupFloat_800E2570(6.0f).value;
static const float s_edgeSearchOffsetX = UnkStartupFloat_800E2570(3.0f).value;

Fall::Fall(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 2) {}

Fall::~Fall() {}

bool Fall::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Fall::fn_802EB4B8(int previousId, const InitializeArgs &) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 2);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0);
    m_player->field_0xA0.Set(3);
    m_player->field_0xA0.Set(7);
    m_timer = 0.5f;
    switch (previousId) {
    case 9:
        m_player->field_0xA0.Set(2);
        m_player->field_0xA0.Set(6);
        fn_800806D0();
        break;
    case 5:
        m_player->field_0xA0.Set(6);
        m_timer = 0.0f;
        if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E)) {
            m_player->field_0xA0.Set(2);
            fn_800806D0();
        }
        break;
    case 6:
        m_timer = 0.0f;
        fn_800806D0();
        break;
    case 0x1D:
        m_idList = fn_8003A154(&m_player->m_position);
        break;
    }
    if (previousId != 9) {
        m_player->field_0x230->fn_8006CB7C(3, 10.0f);
    }
}

void Fall::fn_802EB454(int) {
    fn_80080628();
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0);
    m_player->field_0xA0.Reset(3);
    m_player->field_0xA0.Reset(7);
    m_player->field_0xA0.Reset(6);
    m_player->field_0xA0.Reset(2);
}

void Fall::fn_80072420(CharCommand *) {}

void Fall::Update(float dt) {
    AddVector(&m_player->field_0x24, m_player->field_0xB8 * 220.0f);
    if (m_idList.get() == 0 || !fn_80039EDC(m_idList)) {
        m_idList.reset();
        fn_80079720(m_player.get());
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B) &&
            !fn_8006CD78(m_player->field_0xA8.field_0x0, 0x3C)) {
            fn_80093AF8(m_player, 15.0f * dt);
        }
    }
    fn_8009728C(m_player, 0);
    fn_80080784();

    m_timer -= dt;
    if (m_timer <= 0.0f) {
        m_timer = 0.0f;
        Fn8040Vector3 out0;
        Fn8040Vector3 out1;
        boost::weak_ptr<CharInfo> target;
        Fn8040Vector2 offsets(s_edgeSearchOffsetX, s_edgeSearchOffsetY);
        if (fn_80097EB0(&out0, &out1, &target, m_player, &offsets)) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgsEdgeHang(out0, out1, target));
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

    UnkPlayerRecord_800A2FC8 *record = m_player->field_0x278;
    if (record->field_0x24 && (record->field_0x18 & 1) &&
        fn_8040CF90(record->field_0xC, m_player->field_0x18) < 0.0f &&
        record->field_0x20 < fn_8009325C(m_player)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(3));
        return;
    }
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(3));
    }
}

void Fall::fn_80080784() {
    UnkMotionRecord_800AAB74 *motion = m_player->field_0x230->fn_800AA760(0);
    m_effectMatrix =
        fn_8001E044(fn_8001E044(*motion->field_0x0,
                                fn_8040B034(Fn8040Vector3(0.0f, -m_player->fn_8007E514(), 0.0f))),
                    fn_8040B1B0(fn_8000AB90(-90.0f)));
}

void Fall::fn_800806D0() {
    if (lbl_804F1834[m_player->field_0x64].field_0xA) {
        fn_80076CA8(m_player->field_0xA8.field_0x0, 0x35);
        fn_80077950(m_player->field_0x234, 4);
        m_effect = fn_800A2814(m_player->field_0x23C, &m_effectMatrix,
                               lbl_804F1834[m_player->field_0x64].field_0x1C);
        fn_80080784();
    }
}

void Fall::fn_80080628() {
    if (lbl_804F1834[m_player->field_0x64].field_0xA) {
        fn_80076CC8(m_player->field_0xA8.field_0x0, 0x35);
        fn_8007792C(m_player->field_0x234);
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
