/* Player::Shadow::ShadowExecuter (class name from RTTI): Shadow's executer. The file name is
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The player's command handler is a boost::function object built with
 * boost::bind(&ShadowExecuter::OnCommand, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/PlayerShadowExecuter.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/Player.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/StageStatus.h"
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

/* Handles a command in steps, and before each step after the first returns when the command is
 * marked as received:
 * - for every command except ids 1 and 0x17 it first calls PlayerBase::AddHistoryCommand for the
 *   player, and for id 0x106 it calls the player's effect task's fn_800A29E4 and marks it when the
 *   status bit Slow is set;
 * - the current behaviour's OnCommand, when there is a current behaviour;
 * - Player::Executer's OnCommand;
 * - ids 7, 8, 0x108 and 0x115 to 0x117 below, which all mark it;
 * - the command's fn_801D9CFC with the player's m_self. Unless the status bit Invincible or
 * InvincibleForTime is set or the current behaviour's id is 0x1E (the behaviour is not tested for
 * null), id 7 (DamageCommand) passes ChangeBehavior the id 0x1F when the player's slot 18
 * (PlayerBase::IsDamageFatal) returns true, and otherwise InitializeArgsDamage (id 0x1E) with the
 * command's vector at 0x18. Ids 8 and 0x108 pass the ids 0x1F and 6. Ids 0x115, 0x116 and 0x117
 * call slots 8, 9 and 10 of the player's weapon (0x238) when the status bit HasWeapon is set. */
void ShadowExecuter::OnCommand(CharCommand &command) {
    if (command.m_type != 1 && command.m_type != 0x17) {
        m_player->AddHistoryCommand();
    }
    switch (command.m_type) {
    case 0x106:
        if (m_player->m_status.Test(PlayerStatus::Slow)) {
            fn_800A29E4(m_player->m_effect);
            command.m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    if (m_behavior.get() != 0) {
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
    case 7:
        if (!m_player->m_status.Test(PlayerStatus::Invincible) &&
            !m_player->m_status.Test(PlayerStatus::InvincibleForTime) &&
            m_behavior->m_id != Behavior::Type::Damage) {
            if (m_player->IsDamageFatal()) {
                ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Dead));
            } else {
                DamageCommand &damage = dynamic_cast<DamageCommand &>(command);
                ChangeBehavior(Behavior::InitializeArgsDamage(damage.field_0x18));
            }
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 8:
        ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Dead));
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x108:
        ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::JumpDash));
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x115:
        if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
            m_player->m_weapon->UnkSlot8();
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x116:
        if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
            m_player->m_weapon->UnkSlot9();
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x117:
        if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
            m_player->m_weapon->UnkSlot10();
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    command.fn_801D9CFC(m_player->m_self);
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
            fn_800A2C00(m_player->m_effect);
        } else if (stageStatus->m_gauges.m_states[HeroDarkGauges::HERO].value >=
                   stageStatus->m_gauges.m_states[HeroDarkGauges::HERO].max) {
            fn_800A2BD8(m_player->m_effect);
        }
    }
}

/* When the status bit Super is set and StageStatus::GetPlayer does not return null for the player's
 * word at 0x54: adds the float that the player's pointer at 0x60 refers to to m_superTime, and when
 * that reaches 1, takes 1 off and, unless bit 1 of the player's flags at 0x214 is set, takes one of
 * the player's rings. When there is no ring left, it passes ChangeBehavior the id 0x1F when
 * SuperFlight is set, and otherwise calls the player's effect task's fn_800A2B44. */
void ShadowExecuter::UpdateSuper() {
    if (!m_player->m_status.Test(PlayerStatus::Super)) {
        return;
    }
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_player->field_0x54);
    if (playerStatus == 0) {
        return;
    }

    m_superTime += *m_player->field_0x60;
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
            fn_800A2B44(m_player->m_effect);
        }
    }
}

void ShadowExecuter::UpdateSlow() {
    if (m_player->m_status.Test(PlayerStatus::Slow)) {
        if (StageStatus::Instance()->m_gauges.m_states[HeroDarkGauges::HERO].value <= 0.0f ||
            !m_player->m_status.Test(PlayerStatus::HeroAwake)) {
            fn_800A29E4(m_player->m_effect);
        }
    }
}

Executer *CreateExecuter(Task *parent, const boost::shared_ptr<PlayerBase> &player) {
    return new ShadowExecuter(parent, player);
}

} // namespace Shadow
} // namespace Player
