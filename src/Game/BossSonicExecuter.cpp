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
#include "Game/Npc.h"
#include "Game/Player.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerCommands.h"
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

/* Player::Npc::BossSonic::BossSonicExecuter (class name from RTTI, with Task and Player::Executer
 * as its bases): Boss Sonic's executer, 0x60 bytes. Its constructor names the task
 * "BossSonicExecuter" and makes OnCommand the handler of the player's command unit at 0x21C. The
 * method names are inferred.
 *
 * Unchecked contract (USA (GUPE8P) addresses): the NPC must be live, with its command unit at
 * 0x21C (loaded at 0x803397B8 in the constructor) and its task at 0x268 (Update, 0x80339348); the
 * handler's ids 7 and 8 read the current behaviour and the player's controller at 0x224 without a
 * test (0x80339100 and 0x803391A8), and ids 0x16 and 0x501 use m_work without a test. A command
 * with id 7 must be a DamageCommand and one with id 0x16 an AnnounceAttackCommand (or derived from
 * them): the handler casts on the id alone, without a dynamic_cast. As with the other executers,
 * the handler is registered with a raw this and neither destructor removes it, so commands must
 * stop reaching the unit, or its handler must be replaced, before the executer is destroyed. */
class BossSonicExecuter : public Executer {
  public:
    BossSonicExecuter(Task *parent, const boost::shared_ptr<Npc> &npc,
                      const boost::shared_ptr<BossSonicWork> &work);
    virtual ~BossSonicExecuter();
    /* Calls the NPC's fn_80073AD0 and Player::Executer's fn_800A7D78, then marks the NPC's task
     * at 0x268 finished when there is no work or m_partner has expired; dt is not read. */
    virtual void Update(float dt);

    /* The command handler (see the definition; name inferred). */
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
    m_player->field_0x21C->m_handler =
        CharCommandHandler(boost::bind(&BossSonicExecuter::OnCommand, this, _1));
}

BossSonicExecuter::~BossSonicExecuter() {}

void BossSonicExecuter::Update(float) {
    m_npc->fn_80073AD0();
    fn_800A7D78();
    if (m_work.get() == 0 || m_work->m_partner.expired()) {
        m_npc->field_0x268->Finish();
    }
}

/* Handles a command in steps, returning before each step after the first when the command is marked
 * as received:
 * - for every command except id 1, fn_80078D10 for the player, then the current behaviour's
 *   fn_80072420 when there is a current behaviour;
 * - Player::Executer's fn_800A78FC;
 * - by id: 0x501 sets BossSonicWork::FLAG_TO_UNDER; 0x16 (AnnounceAttackCommand) sets
 *   FLAG_COUNTER_ATTACK for the value 0 at the command's 0x1C and FLAG_DODGE for the value 4; id 8
 *   passes the controller Control::InitializeArgs(4); id 0x108 passes fn_800A7F14
 *   Behavior::InitializeArgs(6); id 7 passes fn_800A7F14 InitializeArgsDamage (id 0x1E) when the
 *   status bits Invincible and InvincibleForTime are clear and m_behavior->m_id != 0x1E. Ids 7,
 *   0x16, 0x101 and 0x108 mark the command;
 * - the command's fn_801D9CFC with the player's weak pointer at 0x260.
 * Unlike the other executers' handlers, id 7 does not use a dynamic_cast: it tests the id again and
 * reads the vector at 0x18 as a DamageCommand's only when it is 7, which the switch already
 * ensures, and otherwise passes (0, 1, 0) (USA (GUPE8P) 0x80339110-0x8033915C). */
void BossSonicExecuter::OnCommand(CharCommand &command) {
    if (command.m_type != 1) {
        m_player->fn_80078D10();
    }
    if (m_behavior.get() != 0) {
        m_behavior->fn_80072420(&command);
    }
    if (command.m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    fn_800A78FC(&command);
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
            !m_player->m_status.Test(PlayerStatus::InvincibleForTime) && m_behavior->m_id != 0x1E) {
            if (command.m_type == 7) {
                DamageCommand &damage = static_cast<DamageCommand &>(command);
                fn_800A7F14(Behavior::InitializeArgsDamage(damage.field_0x18));
            } else {
                fn_800A7F14(Behavior::InitializeArgsDamage(Vector3(0.0f, 1.0f, 0.0f)));
            }
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 8:
        m_player->field_0x224->fn_8009EBA4(Control::InitializeArgs(4));
        break;
    case 0x108:
        fn_800A7F14(Behavior::InitializeArgs(6));
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x16: {
        AnnounceAttackCommand &announce = static_cast<AnnounceAttackCommand &>(command);
        switch (announce.field_0x1C) {
        case 0:
            m_work->SetFlag(BossSonicWork::FLAG_COUNTER_ATTACK);
            break;
        case 4:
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

    command.fn_801D9CFC(m_player->field_0x260);
}

Executer *CreateExecuter(Task *parent, const boost::shared_ptr<Npc> &npc,
                         const boost::shared_ptr<BossSonicWork> &work) {
    return new BossSonicExecuter(parent, npc, work);
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player
