/* Player::Behavior::Dead (class name from RTTI): dead behaviour. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerBehaviorDead.h"
#include "Game/CharCommand.h"
#include "Game/EffectElement.h"
#include "Game/Player.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/SoundBase.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80074470.h"

namespace Player {
namespace Behavior {

Dead::Dead(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, "Dead", Type::Dead) {}

Dead::~Dead() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
}

bool Dead::CanInitialize(Type::Id previousId, const InitializeArgs &) {
    if (previousId == Type::Dead) {
        return false;
    }
    return !g_gameState.currentStage.isDeathDisabled;
}

void Dead::Initialize(Type::Id, const InitializeArgs &) {
    m_player->DropHeldObject();
    if (m_player->m_weapon != 0) {
        m_player->m_weapon->UnkSlot11();
    }
    if (m_player->m_status.Test(PlayerStatus::Super)) {
        m_player->m_effect->StopSuper();
    }
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_status.Set(PlayerStatus::Dead);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_DEAD, 5.0f);
    m_player->EndAwake();
    m_player->StartIgnoreInput();
    bool flag = m_player->m_status.Test(PlayerStatus::OnGround);
    int sound = 0x11;
    if (flag) {
        sound = 0x10;
    }
    m_player->m_sound->PlaySound(sound);
    if (m_player->m_status.Test(PlayerStatus::FallDead)) {
        int effectId = -1;
        switch (g_gameState.currentStage.stageId) {
        case 0x1F4:
            effectId = 0x272;
            break;
        case 0x25B:
            effectId = 0x276;
            break;
        }
        if (effectId > 0) {
            m_effect = m_player->m_effect->LaunchEffect(effectId);
        }
    }
    m_requested = false;
}

void Dead::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::Dead);
    m_player->m_status.Reset(PlayerStatus::FallDead);
    m_player->EndIgnoreInput();
}

void Dead::OnCommand(CharCommand *command) {
    if (command->m_type >= 0x100) {
        switch (command->m_type) {
        case 0x15:
        case 0x101:
        case 0x117:
        case 0x127:
        case 0x137:
            break;
        default:
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        }
    }
}

void Dead::Update(float) {
    if (!m_requested) {
        UnkManager_80074470 *mgr = UnkManager_80074470::Instance();
        if (mgr->field_0x8 == StageAction::Play && mgr->m_entry == StageAction::None) {
            m_requested = true;
            mgr->fn_80175EEC(StageAction::Dead, false);
        }
    }
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    if (!m_effect.expired()) {
        boost::shared_ptr< ::Effect::System::EffectElement> element(m_effect.lock());
        element->SetBasePosition(m_player->m_position);
    }
}

Behavior *Dead::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Dead(player);
}

const BehaviorDesc g_deadBehaviorDesc = {Dead::Create, 0, 0};

} // namespace Behavior
} // namespace Player
