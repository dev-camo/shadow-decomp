/* Player::Behavior::Dead (class name from RTTI): the player is dead. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Player/PlayerBehaviorDead.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/Player/SoundBase.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"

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
    if (m_player->m_weapon) {
        m_player->m_weapon->CastWeapon();
    }
    if (m_player->m_status.Test(PlayerStatus::Super)) {
        m_player->m_effect->StopSuper();
    }
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_status.Set(PlayerStatus::Dead);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_DEAD, 5.0f);
    m_player->EndAwake();
    m_player->StartIgnoreInput();
    bool onGround = m_player->m_status.Test(PlayerStatus::OnGround);
    int sound = 0x11;
    if (onGround) {
        sound = 0x10;
    }
    m_player->m_sound->PlaySound(sound);
    if (m_player->m_status.Test(PlayerStatus::FallDead)) {
        int effectId = -1;
        switch (g_gameState.currentStage.stageNumber) {
        case 500:
            effectId = COMMON_EFFECT_USER_MAT1_0500;
            break;
        case 603:
            effectId = COMMON_EFFECT_USER_MAT1_0603;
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
    /* The types from TYPE_DUMMY on are those that the common commands do not have, so
     * TYPE_CONTROL_VEHICLE never comes to the switch. */
    if (command->m_type >= PlayerCommand::TYPE_DUMMY) {
        switch (command->m_type) {
        case PlayerCommand::TYPE_CANCEL_BEHAVIOR:
        case PlayerCommand::TYPE_IGNORE_INPUT:
        case PlayerCommand::TYPE_RESET:
        case PlayerCommand::TYPE_END_USE_WEAPON:
        case CharCommand::TYPE_CONTROL_VEHICLE:
            break;
        default:
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        }
    }
}

void Dead::Update(float) {
    if (!m_requested) {
        StageActionManager *manager = StageActionManager::Instance();
        if (manager->m_actionId == StageAction::Play && manager->m_entry == StageAction::None) {
            m_requested = true;
            manager->ChangeEntry(StageAction::Dead, false);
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
