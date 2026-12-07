/* Player::Behavior::Dead (class name from RTTI): dead behaviour. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerBehaviorDead.h"
#include "Game/CharCommand.h"
#include "Game/EffectElement.h"
#include "Game/Player.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/SoundBase.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80074470.h"

namespace Player {
namespace Behavior {

Dead::Dead(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, "Dead", 0x1F) {}

Dead::~Dead() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
}

bool Dead::fn_802EB530(int previousId, const InitializeArgs &) {
    if (previousId == 0x1F) {
        return false;
    }
    return !lbl_8057D6A0.field_0xA8.field_0xD;
}

void Dead::fn_802EB4B8(int, const InitializeArgs &) {
    m_player->fn_80073600();
    if (m_player->field_0x238 != 0) {
        m_player->field_0x238->UnkSlot11();
    }
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x24)) {
        fn_800A2B44(m_player->field_0x23C);
    }
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x12);
    m_player->field_0x230->fn_8006CB7C(0x2A, 5.0f);
    fn_800794C8(m_player.get());
    fn_8007922C(m_player.get());
    bool flag = fn_8006CD78(m_player->field_0xA8.field_0x0, 0x2);
    int sound = 0x11;
    if (flag) {
        sound = 0x10;
    }
    m_player->field_0x240->fn_80305CA8(sound);
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x13)) {
        int effectId = -1;
        switch (lbl_8057D6A0.field_0xA8.field_0x0) {
        case 0x1F4:
            effectId = 0x272;
            break;
        case 0x25B:
            effectId = 0x276;
            break;
        }
        if (effectId > 0) {
            m_effect = fn_800A2754(m_player->field_0x23C, effectId);
        }
    }
    m_requested = false;
}

void Dead::fn_802EB454(int) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x12);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x13);
    fn_800791BC(m_player.get());
}

void Dead::fn_80072420(CharCommand *command) {
    if (command->m_type >= 0x100) {
        switch (command->m_type) {
        case 0x15:
        case 0x101:
        case 0x117:
        case 0x127:
        case 0x137:
            break;
        default:
            command->m_flags |= 0x2;
            break;
        }
    }
}

void Dead::Update(float) {
    if (!m_requested) {
        UnkManager_80074470 *mgr = fn_80074470();
        if (mgr->field_0x8 == 3 && mgr->field_0xC == 0) {
            m_requested = true;
            mgr->fn_80175EEC(9, false);
        }
    }
    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);
    if (!m_effect.expired()) {
        boost::shared_ptr< ::Effect::System::EffectElement> element(m_effect.lock());
        fn_80425E4C(element.get(), &m_player->m_position);
    }
}

Behavior *Dead::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Dead(player);
}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFB10 = {Player::Behavior::Dead::Create,
                                                                   0, 0};
