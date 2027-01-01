#include "Game/Player/Npc/NpcKnuckles.h"

#include "Game/Math/MetersToUnits.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/Npc/NpcKnucklesMotion.h"
#include "Game/Player/Npc/NpcManage.h"
#include "Game/Player/Npc/NpcSonicType.h"
#include "Game/Player/Npc/NpcSound.h"
#include "Game/Player/Npc/NpcTarget.h"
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

/* The character name (name inferred). The original has one "Knuckles" (USA (GUPE8P) 0x804EE598),
 * before the RTTI names in .rodata, for both the constructor and the task name; a string literal
 * would be placed after them. */
static const char s_name[] = "Knuckles";

/* The radius of the character's collision sphere, and the height of its centre above the origin of
 * the model (name inferred). */
static const float s_radius = MetersToUnits(0.5f);

namespace Player {
namespace Npc {
namespace Knuckles {

/* Player::Npc::Knuckles::NpcKnuckles (class name from RTTI, with Player::Npc::Npc as its base):
 * Knuckles as a non-player character. It adds no members; its own functions build the NPC's
 * tasks. */
class NpcKnuckles : public Npc {
  public:
    NpcKnuckles();
    virtual ~NpcKnuckles();
    /* Creates the NPC's tasks and passes the NPC to them (slot name kept from PlayerBase). */
    virtual void Initialize();

    /* Allocates the NPC, points its m_self at it and creates its tasks (name inferred). The
     * allocation is unchecked: the shared pointer takes a null pointer when it fails, and the next
     * statement then reads through it. */
    static boost::shared_ptr<Npc> Create();
};

boost::shared_ptr<Npc> NpcKnuckles::Create() {
    boost::shared_ptr<Npc> npc = boost::shared_ptr<Npc>(new NpcKnuckles);
    npc->m_self = npc;
    npc->Initialize();
    return npc;
}

NpcKnuckles::NpcKnuckles() : Npc(CATEGORY_NPC, CHARACTER_KNUCKLES, s_name, Mission::Type::Hero) {
    SetRadius(s_radius);
    SetCenterHeight(s_radius);
}

NpcKnuckles::~NpcKnuckles() {}

/* The NPC must be owned by a shared pointer and its m_self must refer to it (Create sets it), or
 * the cast gives an empty pointer that the task constructors then read. The watch task
 * (m_watchTask) is created under the Controller root and the named task (m_rootTask) under the
 * Player root. The wait task and the controller are created under the watch task; the collision,
 * executer, motion, attack, effect and sound tasks under the named task. The named task must be
 * allocated, because its name is stored at once, and the controller and the executer must have
 * registered themselves in m_controller and m_executer, because the factory setters at the end call
 * them. The results of the other creators (the motion and sound creators, for example) are not
 * used. */
void NpcKnuckles::Initialize() {
    boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(m_self.lock());

    m_watchTask = NpcWatch::Create(TaskManager::Instance()->GetTaskRoot(TaskRoot::Controller), npc);
    m_rootTask = new Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::Player));
    m_rootTask->m_name = s_name;
    CreatePlayerWaitTask(m_watchTask, m_self);

    PlayerBase::Initialize();

    m_target = new NpcTarget(npc);
    new Controller(m_watchTask, npc);
    CharaColliMove::Create(m_rootTask, npc);
    SonicType::CreateExecuter(m_rootTask, npc);
    CreateMotion(m_rootTask, npc);
    new Attack(m_rootTask, npc);
    new Effect(m_rootTask, npc);
    CreateSound(m_rootTask, npc);
    m_charaColli = new PlayerCharaColli(npc);
    m_controller->SetFactory(SonicType::CreateControlFactory(npc));
    m_executer->SetFactory(SonicType::CreateBehaviorFactory(npc));
    DisappearAtOnce();
}

/* Registers the new NPC, starts its control Npc and gives its input the pad of user 1. Does none of
 * this when Create returns a null pointer. */
boost::weak_ptr<CharInfo> Spawn() {
    boost::shared_ptr<Npc> npc = NpcKnuckles::Create();
    if (npc) {
        NpcManager::Instance()->Register(npc);
        npc->m_controller->ChangeControl(Control::InitializeArgs(Control::Type::Npc));
        npc->GetInput()->SetUser(1);
    }
    return npc;
}

} // namespace Knuckles
} // namespace Npc
} // namespace Player
