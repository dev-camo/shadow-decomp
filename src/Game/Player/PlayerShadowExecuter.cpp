/* Player::Shadow::ShadowExecuter (class name from RTTI): Shadow's executer. The file name is
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The player's command handler is a boost::function object built with
 * boost::bind(&ShadowExecuter::OnCommand, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Player/PlayerShadowExecuter.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/Stage/Status/StageStatus.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

namespace Player {
namespace Shadow {

ShadowExecuter::ShadowExecuter(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Executer(parent, player) {
    m_name = "ShadowExecuter";
    m_player->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ShadowExecuter::OnCommand, this, _1));
    m_superTime = 0.0f;
}

ShadowExecuter::~ShadowExecuter() {}

void ShadowExecuter::Update(float) {
    UpdateHeldObject();
    UpdateAwake();
    UpdateSuper();
    UpdateSlow();
    UpdatePlayer();
}

/* Handles a command that was sent to the player, in these steps. The command is done once a step
 * has marked it as received:
 * - Each command but AccelerateInputCommand and SetTransparentCommand is passed on to
 *   PlayerBase::AddHistoryCommand. A StartActionCommand ends the slow time while the status bit
 *   Slow is set (Effect::StopSlow) and is marked.
 * - The current behaviour's OnCommand.
 * - Player::Executer's OnCommand.
 * - DamageCommand changes to Dead when PlayerBase::IsDamageFatal is true, otherwise to Damage,
 *   unless the status bit Invincible or InvincibleForTime is set or the behaviour is Damage
 *   already. DeadCommand changes to Dead, JumpDashCommand to JumpDash. StartUseWeaponCommand,
 *   CancelUseWeaponCommand and EndUseWeaponCommand call StartUse, CancelUse and EndUse of the
 *   player's weapon while the status bit HasWeapon is set. All of these are marked.
 * - The command's own Execute, with the player.
 *
 * The player must have a behaviour when a DamageCommand comes (unchecked). */
void ShadowExecuter::OnCommand(CharCommand &command) {
    if (command.m_type != CharCommand::TYPE_ACCELERATE_INPUT &&
        command.m_type != CharCommand::TYPE_SET_TRANSPARENT) {
        m_player->AddHistoryCommand(command);
    }
    switch (command.m_type) {
    case PlayerCommand::TYPE_START_ACTION:
        if (m_player->m_status.Test(PlayerStatus::Slow)) {
            m_player->m_effect->StopSlow();
            command.m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    if (m_behavior) {
        boost::shared_ptr<Behavior::Behavior> behavior = m_behavior;
        behavior->OnCommand(&command);
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    Executer::OnCommand(&command);
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    switch (command.m_type) {
    case CharCommand::TYPE_DAMAGE:
        if (!m_player->m_status.Test(PlayerStatus::Invincible) &&
            !m_player->m_status.Test(PlayerStatus::InvincibleForTime) &&
            m_behavior->m_id != Behavior::Type::Damage) {
            if (m_player->IsDamageFatal()) {
                ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Dead));
            } else {
                DamageCommand &damage = dynamic_cast<DamageCommand &>(command);
                ChangeBehavior(Behavior::InitializeArgsDamage(damage.m_direction));
            }
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_DEAD:
        ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Dead));
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_JUMP_DASH:
        ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::JumpDash));
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_START_USE_WEAPON:
        if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
            m_player->m_weapon->StartUse();
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_CANCEL_USE_WEAPON:
        if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
            m_player->m_weapon->CancelUse();
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_END_USE_WEAPON:
        if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
            m_player->m_weapon->EndUse();
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    command.Execute(m_player->m_self);
    /* Each step that the comment above lists ends with the same test, the last one included: the
     * original loads the flags and tests the bit after the last call too (USA (GUPE8P)
     * 0x800AF8C8-0x800AF8CC), with nothing left to skip. */
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }
}

void ShadowExecuter::UpdateHeldObject() {
    boost::shared_ptr<Player> player = boost::dynamic_pointer_cast<Player>(m_player);
    if (player->m_status.Test(PlayerStatus::HoldObject) && player->GetHeldObject().expired()) {
        player->ClearHeldObject();
    }
}

void ShadowExecuter::UpdateAwake() {
    if (!m_player->m_status.Test(PlayerStatus::Drive) &&
        !m_player->m_status.Test(PlayerStatus::DarkAwake) &&
        !m_player->m_status.Test(PlayerStatus::HeroAwake)) {
        StageStatus *stageStatus = StageStatus::Instance();
        if (stageStatus->m_gauges.m_states[HeroDarkGauges::DARK].value >=
            stageStatus->m_gauges.m_states[HeroDarkGauges::DARK].max) {
            m_player->m_effect->StartDarkAwake();
        } else if (stageStatus->m_gauges.m_states[HeroDarkGauges::HERO].value >=
                   stageStatus->m_gauges.m_states[HeroDarkGauges::HERO].max) {
            m_player->m_effect->StartHeroAwake();
        }
    }
}

/* While the status bit Super is set, takes one of the player's rings each second, unless bit 1 of
 * the player's flags at 0x214 is set. When no ring is left, the player dies (Dead) while
 * SuperFlight is set, and otherwise loses Super (Effect::StopSuper). */
void ShadowExecuter::UpdateSuper() {
    if (m_player->m_status.Test(PlayerStatus::Super)) {
        PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_player->GetUserID());
        if (playerStatus) {
            m_superTime += m_player->GetFrameTime()->time;
            if (m_superTime >= 1.0f) {
                m_superTime -= 1.0f;
                if (!m_player->field_0x214.Test(1)) {
                    playerStatus->m_rings.Add(-1);
                }
            }
            if (playerStatus->m_rings.Get() <= 0) {
                if (m_player->m_status.Test(PlayerStatus::SuperFlight)) {
                    ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Dead));
                } else {
                    m_player->m_effect->StopSuper();
                }
            }
        }
    }
}

void ShadowExecuter::UpdateSlow() {
    if (m_player->m_status.Test(PlayerStatus::Slow)) {
        if (StageStatus::Instance()->m_gauges.m_states[HeroDarkGauges::HERO].value <= 0.0f ||
            !m_player->m_status.Test(PlayerStatus::HeroAwake)) {
            m_player->m_effect->StopSlow();
        }
    }
}

Executer *CreateExecuter(Task *parent, const boost::shared_ptr<PlayerBase> &player) {
    return new ShadowExecuter(parent, player);
}

} // namespace Shadow
} // namespace Player
