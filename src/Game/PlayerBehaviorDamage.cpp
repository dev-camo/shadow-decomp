/* Player::Behavior::Damage (class name from RTTI): player damage/knockback behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorDamage.h"
#include "Game/Player.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/UnkObject_80169BB0.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Damage";

/* The knockback speed used when player flag 0x25 is set (name inferred from that use).
 * Matching workaround: UnkStartupFloat_800E2570 produces the dynamic startup float initializer in
 * __sinit_PlayerBehaviorDamage_cpp (USA 0x8007D024) and .ctors entry (USA 0x804A9CA4), placing
 * s_flag25KnockbackSpeed (700.0f) in .sbss (USA 0x805EE3B8) instead of folding it into .sdata2.
 * Revisit when the original startup initializer expression is identified. */
static const float s_flag25KnockbackSpeed = UnkStartupFloat_800E2570(700.0f).value;

Damage::Damage(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x1E) {}

Damage::~Damage() {}

void Damage::fn_80072420(CharCommand *) {}

bool Damage::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Damage::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsDamage &damageArgs = dynamic_cast<const InitializeArgsDamage &>(args);
    m_player->fn_80073600();
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x11);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x44);
    fn_80095AD0(m_player->field_0x248);

    if (!(damageArgs.field_0x8.x * damageArgs.field_0x8.x +
              damageArgs.field_0x8.y * damageArgs.field_0x8.y +
              damageArgs.field_0x8.z * damageArgs.field_0x8.z <
          0.0001f)) {
        fn_80093BA0(m_player, fn_80016284(damageArgs.field_0x8), 1.0f);
    }

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x25)) {
        m_player->field_0x230->fn_8006CB7C(0x2D, 5.0f);
        fn_80076CC8(m_player->field_0xA8.field_0x0, 2);
        m_player->field_0x18 = fn_800796DC(m_player.get()) * -s_flag25KnockbackSpeed;
    } else {
        fn_80076CA8(m_player->field_0xA8.field_0x0, 0);
        m_player->field_0x230->fn_8006CB7C(0x29, 5.0f);
        fn_80076CC8(m_player->field_0xA8.field_0x0, 2);
        m_player->field_0x18 =
            fn_80079698(m_player.get()) * 100.0f - fn_800796DC(m_player.get()) * 100.0f;
        fn_800B7D48(m_player, 10);
    }

    m_player->field_0x240->fn_80305CA8(0xF);
    fn_8034DF48(4, m_player->field_0x54);
    m_state = 0;
    m_subState = 0;
    m_timer = 0.0f;
}

void Damage::fn_802EB454(int) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x11);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x44);
    fn_80079028(m_player.get(), 2.0f);
}

void Damage::Update(float dt) {
    m_timer += dt;
    switch (m_state) {
    case 0:
        m_state = 1;
        m_subState = 0;
        break;
    case 1:
        if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x25) &&
            !fn_8006CD78(m_player->field_0xA8.field_0x0, 2) && m_timer >= 1.5f) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        } else if (fn_800A9E1C(m_player)) {
            m_state = 2;
            m_subState = 0;
        }
        break;
    case 2:
        fn_8007C9F4();
        break;
    }

    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);
}

void Damage::fn_8007C9F4() {
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x25)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(0x22));
    } else {
        fn_80079028(m_player.get(), 2.0f);
        switch (m_subState) {
        case 0: {
            fn_80076CC8(m_player->field_0xA8.field_0x0, 2);
            AddVector(&m_player->field_0x18, m_player->field_0xF4 * 130.0f);
            Fn8040Vector3 groundVel(fn_80078D58(m_player.get()));
            if (fn_8040CF90(groundVel, m_player->field_0x18) >= 0.0f) {
                AddVector(&m_player->field_0x18, groundVel);
            }
            m_player->field_0x230->fn_8006CB7C(0xC, 15.0f);
            m_subState++;
            break;
        }
        case 1:
            if (fn_800B7B58(m_player) || fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
                m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
                m_subState++;
            }
            break;
        }
    }
}

Behavior *Damage::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Damage(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_8007C9A8(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFA7C = {Player::Behavior::Damage::Create,
                                                                   fn_8007C9A8, 0};
