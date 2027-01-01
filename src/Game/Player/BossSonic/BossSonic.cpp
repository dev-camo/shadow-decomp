#include "Game/Player/BossSonic/BossSonic.h"

#include "Game/Player/BossSonic/BossSonicControlRestart.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/Npc/NpcManage.h"
#include "Game/Player/Npc/NpcMotion.h"
#include "Game/Player/Npc/NpcSonicType.h"
#include "Game/Player/Npc/NpcSound.h"
#include "Game/Player/Npc/NpcWatch.h"
#include "Game/Player/PlayerAttack.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerCharaColliMove.h"
#include "Game/Player/PlayerControl.h"
#include "Game/Player/PlayerController.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerInput.h"
#include "Game/Player/PlayerWatch.h"
#include "Game/System/Task.h"
#include "Game/Common/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The character name (name inferred), used for the constructor and the task name. */
static const char s_name[] = "BossSonic";

/* The radius of the character's collision sphere, and the height of its centre above the origin of
 * the model (name inferred). */
static const float s_radius = MetersToUnits(0.5f);
/* The greatest distance at which Boss Sonic is shown (name inferred). */
static const float s_maxDistance = MetersToUnits(1300.0f);

namespace Player {
namespace Npc {
namespace BossSonic {

/* Player::Npc::BossSonic::BossSonic (class name from RTTI, with Player::Npc::Npc as its base):
 * Sonic as a boss. It owns a BossSonicWork, which its tasks and controls share. */
class BossSonic : public Npc {
  public:
    BossSonic();
    virtual ~BossSonic();
    virtual bool IsPlayerOrNpc() {
        return false;
    }
    virtual bool CanGetItem() {
        return false;
    }
    virtual bool IsPlayerOrNpcCharacter() {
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
CHECK_OFFSETOF_GC(BossSonic, m_work, 0x294);
CHECK_SIZEOF_GC(BossSonic, 0x29C);
CHECK_SIZEOF_PS2(BossSonic, 0x340);

boost::shared_ptr<Npc> BossSonic::Create(const boost::shared_ptr<CharInfo> &partner) {
    boost::shared_ptr<BossSonic> boss = boost::shared_ptr<BossSonic>(new BossSonic);
    boss->m_self = boss;
    boss->Initialize(boss, partner);
    return boss;
}

BossSonic::BossSonic() : Npc(CATEGORY_ENEMY, CHARACTER_BOSS_SONIC, s_name, Mission::Type::Hero) {
    m_category = CATEGORY_ENEMY;
    SetRadius(s_radius);
    SetCenterHeight(s_radius);
    SetMaxDistance(s_maxDistance);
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

    m_watchTask = NpcWatch::Create(TaskManager::Instance()->GetTaskRoot(TaskRoot::Controller), npc);
    m_rootTask = new Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::Player));
    m_rootTask->m_name = s_name;
    CreatePlayerWaitTask(m_watchTask, m_self);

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
    DisappearAtOnce();
    SetContactRange(0.0f);
}

boost::weak_ptr<CharInfo> Spawn(const boost::shared_ptr<CharInfo> &partner) {
    boost::shared_ptr<Npc> npc = BossSonic::Create(partner);
    if (npc) {
        NpcManager::Instance()->Register(npc);
        npc->m_controller->ChangeControl(Control::InitializeArgs(Control::Type::Npc));
        npc->GetInput()->SetUser(1);
    }
    return npc;
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player
