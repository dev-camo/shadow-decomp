/* Player::Npc::BossSonic::BossSonicExecuter (class name from RTTI): Boss Sonic's executer. The
 * file name is inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The player's command handler is a boost::function object built with
 * boost::bind(&BossSonicExecuter::OnCommand, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/BossSonic.h"
#include "Game/BossSonicControlRestart.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharCommonCommand.h"
#include "Game/Npc.h"
#include "Game/Player.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerController.h"
#include "Game/PlayerExecuter.h"
#include "Game/Task.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Npc {
namespace BossSonic {

/* Player::Npc::BossSonic::BossSonicExecuter (class name from RTTI): Boss Sonic's executer, 0x60
 * bytes. Its constructor makes OnCommand the handler of the NPC's command unit. Nothing takes the
 * handler out of the unit again, so the unit must not get a command after the executer is gone
 * (unchecked). The names of the functions are inferred. */
class BossSonicExecuter : public Executer {
  public:
    BossSonicExecuter(Task *parent, const boost::shared_ptr<Npc> &npc,
                      const boost::shared_ptr<BossSonicWork> &work);
    virtual ~BossSonicExecuter();
    /* Calls the NPC's Update and then UpdatePlayer. Ends the boss (m_watchTask) when there is no
     * work or m_partner no longer exists. dt is not read. */
    virtual void Update(float dt);

    /* The command handler (see the definition). */
    void OnCommand(CharCommand &command);

    /* The NPC that the constructor is given (the same object as m_player). */
    /* 0x50 */ boost::shared_ptr<Npc> m_npc;
    /* 0x58 */ boost::shared_ptr<BossSonicWork> m_work;
};
CHECK_SIZEOF(BossSonicExecuter, 0x60);

BossSonicExecuter::BossSonicExecuter(Task *parent, const boost::shared_ptr<Npc> &npc,
                                     const boost::shared_ptr<BossSonicWork> &work)
    : Executer(parent, npc), m_npc(npc), m_work(work) {
    m_name = "BossSonicExecuter";
    m_player->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&BossSonicExecuter::OnCommand, this, _1));
}

BossSonicExecuter::~BossSonicExecuter() {}

void BossSonicExecuter::Update(float) {
    m_npc->Update();
    UpdatePlayer();
    if (m_work.get() == 0 || m_work->m_partner.expired()) {
        m_npc->m_watchTask->Finish();
    }
}

/* Handles a command that was sent to the boss, in these steps. The command is done once a step has
 * marked it as received:
 * - Each command but AccelerateInputCommand (1) is passed on to PlayerBase::AddHistoryCommand. Then
 *   the current behaviour's OnCommand.
 * - Player::Executer's OnCommand.
 * - DamageCommand (7) changes to Damage, unless the status bit Invincible or InvincibleForTime is
 *   set or the behaviour is Damage already. JumpDashCommand (0x108) changes to JumpDash.
 *   AnnounceAttackCommand (0x16) sets FLAG_COUNTER_ATTACK of the work for a homing attack, and
 *   FLAG_DODGE for a gun. CancelBehaviorCommand (0x101) does nothing. These four are marked.
 *   DeadCommand (8), which changes to the control Restart, and Boss::Diablon::ToUnderCommand
 *   (0x501), which sets FLAG_TO_UNDER of the work, are not.
 * - The command's own Execute, with the boss.
 *
 * The boss must have a behaviour when a DamageCommand comes (unchecked). The original tests the id
 * of that command a second time, and has the vector (0, 1, 0) for any other command, which cannot
 * come there (USA (GUPE8P) 0x80339110-0x8033915C). */
void BossSonicExecuter::OnCommand(CharCommand &command) {
    if (command.m_type != 1) {
        m_player->AddHistoryCommand();
    }
    if (m_behavior.get() != 0) {
        m_behavior->OnCommand(&command);
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    Executer::OnCommand(&command);
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    switch (command.m_type) {
    case 0x501:
        m_work->SetFlag(BossSonicWork::FLAG_TO_UNDER);
        break;
    case 0x101:
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 7:
        if (!m_player->m_status.Test(PlayerStatus::Invincible) &&
            !m_player->m_status.Test(PlayerStatus::InvincibleForTime) &&
            m_behavior->m_id != Behavior::Type::Damage) {
            if (command.m_type == 7) {
                DamageCommand &damage = static_cast<DamageCommand &>(command);
                ChangeBehavior(Behavior::InitializeArgsDamage(damage.m_direction));
            } else {
                ChangeBehavior(Behavior::InitializeArgsDamage(Vector3(0.0f, 1.0f, 0.0f)));
            }
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 8:
        m_player->m_controller->ChangeControl(Control::InitializeArgs(Control::Type::Restart));
        break;
    case 0x108:
        ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::JumpDash));
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x16: {
        AnnounceAttackCommand &announce = static_cast<AnnounceAttackCommand &>(command);
        switch (announce.m_kind) {
        case AnnounceAttackCommand::KIND_HOMING_ATTACK:
            m_work->SetFlag(BossSonicWork::FLAG_COUNTER_ATTACK);
            break;
        case AnnounceAttackCommand::KIND_GUN:
            m_work->SetFlag(BossSonicWork::FLAG_DODGE);
            break;
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    command.Execute(m_player->m_self);
}

Executer *CreateExecuter(Task *parent, const boost::shared_ptr<Npc> &npc,
                         const boost::shared_ptr<BossSonicWork> &work) {
    return new BossSonicExecuter(parent, npc, work);
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player
