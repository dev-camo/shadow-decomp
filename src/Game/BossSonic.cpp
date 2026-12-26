#include "Game/BossSonic.h"

#include "Game/BossSonicControlRestart.h"
#include "Game/MetersToUnits.h"
#include "Game/Npc.h"
#include "Game/NpcManage.h"
#include "Game/NpcMotion.h"
#include "Game/NpcSonicType.h"
#include "Game/NpcSound.h"
#include "Game/NpcWatch.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerCharaColliMove.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerController.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerInput.h"
#include "Game/PlayerWatch.h"
#include "Game/Task.h"
#include "Game/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The character name (name inferred), used for the constructor and the task name. */
static const char s_name[] = "BossSonic";

/* The radius of the character's collision sphere, which the constructor also passes to
 * fn_80073820 (name inferred). */
static const float s_radius = MetersToUnits(0.5f);
/* The value that the constructor passes to fn_80073838 (name inferred). */
static const float s_value2 = MetersToUnits(1300.0f);

namespace Player {
namespace Npc {
namespace BossSonic {

/* Player::Npc::BossSonic::BossSonic (class name from RTTI, with Player::Npc::Npc as its base):
 * Sonic as a boss. It owns a BossSonicWork, which its tasks and controls share. */
class BossSonic : public Npc {
  public:
    BossSonic();
    virtual ~BossSonic();
    virtual bool fn_80078B2C() {
        return false;
    }
    virtual bool fn_80078B34() {
        return false;
    }
    virtual bool fn_80078B3C() {
        return false;
    }
    /* Creates the NPC's tasks and passes the NPC and its work to them (slot name kept from
     * PlayerBase). */
    virtual void Initialize();

    /* Allocates the boss, points its m_self at it and gives it partner (name inferred). The
     * allocation is unchecked: the shared pointer takes a null pointer when it fails, and the next
     * statement then reads through it. */
    static boost::shared_ptr<Npc> Create(const boost::shared_ptr<CharInfo> &partner);

    /* Creates the work for self, stores partner in it and creates the tasks (name inferred).
     * self must own this boss. The allocation is unchecked: when it fails m_work holds a null
     * pointer and the next statement stores through it. */
    void Initialize(const boost::shared_ptr<BossSonic> &self,
                    const boost::shared_ptr<CharInfo> &partner);

    /* 0x294 */ boost::shared_ptr<BossSonicWork> m_work;
};
CHECK_OFFSETOF(BossSonic, m_work, 0x294);
CHECK_SIZEOF(BossSonic, 0x29C);

boost::shared_ptr<Npc> BossSonic::Create(const boost::shared_ptr<CharInfo> &partner) {
    boost::shared_ptr<BossSonic> boss = boost::shared_ptr<BossSonic>(new BossSonic);
    boss->m_self = boss;
    boss->Initialize(boss, partner);
    return boss;
}

BossSonic::BossSonic() : Npc(3, CHARACTER_BOSS_SONIC, s_name, MISSION_HERO) {
    field_0x5C = 3;
    SetRadius(s_radius);
    fn_80073820(s_radius);
    fn_80073838(s_value2);
}

BossSonic::~BossSonic() {}

void BossSonic::Initialize(const boost::shared_ptr<BossSonic> &self,
                           const boost::shared_ptr<CharInfo> &partner) {
    m_work = boost::shared_ptr<BossSonicWork>(new BossSonicWork(self));
    m_work->m_partner = partner;
    Initialize();
}

/* As NpcSonic's, with Boss Sonic's target, executer and control factory; the executer and the
 * control factory also receive the work. The boss must be owned by a shared pointer and its m_self
 * must refer to it (Create sets it), and m_work must be set (Initialize creates it first). The
 * named task must be allocated, because its name is stored at once, and the controller and the
 * executer must have registered themselves in m_controller and m_executer, because the factory
 * setters at the end call them. */
void BossSonic::Initialize() {
    boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(m_self.lock());

    m_watchTask = fn_80075E30(TaskManager::Instance()->GetTaskRoot(7), npc);
    m_rootTask = new Task(TaskManager::Instance()->GetTaskRoot(13));
    m_rootTask->m_name = s_name;
    fn_800B8310(m_watchTask, m_self);

    PlayerBase::Initialize();

    m_target = new BossSonicTarget(npc);
    new Controller(m_watchTask, npc);
    CharaColliMove::Create(m_rootTask, npc);
    CreateExecuter(m_rootTask, npc, m_work);
    Sonic::CreateMotion(m_rootTask, npc);
    new Attack(m_rootTask, npc);
    new Effect(m_rootTask, npc);
    Sonic::CreateSound(m_rootTask, npc);
    m_charaColli = new PlayerCharaColli(npc);
    m_controller->SetFactory(CreateControlFactory(npc, m_work));
    m_executer->SetFactory(SonicType::CreateBehaviorFactory(npc));
    fn_8007398C();
    fn_80073770(0.0f);
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player

/* Only when Create returns a non-null pointer, the boss is passed to NpcManager::Register with the
 * character manager, its controller is asked for control 2 and its input is given index 1, as for
 * the other NPCs. */
boost::weak_ptr<CharInfo> fn_80293C98(const boost::shared_ptr<CharInfo> &character) {
    boost::shared_ptr<Player::Npc::Npc> npc = Player::Npc::BossSonic::BossSonic::Create(character);
    if (npc) {
        NpcManager::Instance()->Register(npc);
        npc->m_controller->ChangeControl(
            Player::Control::InitializeArgs(Player::Control::Type::Npc));
        npc->GetInput()->SetUser(1);
    }
    return npc;
}
