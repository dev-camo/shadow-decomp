#include "Game/NpcKnuckles.h"

#include "Game/MetersToUnits.h"
#include "Game/Npc.h"
#include "Game/KnucklesMotion.h"
#include "Game/NpcManage.h"
#include "Game/NpcSonicType.h"
#include "Game/NpcSound.h"
#include "Game/NpcTarget.h"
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

/* The character name (name inferred). The original has one "Knuckles" (USA (GUPE8P) 0x804EE598),
 * before the RTTI names in .rodata, for both the constructor and the task name; a string literal
 * would be placed after them. */
static const char s_name[] = "Knuckles";

/* The radius of the character's collision sphere, which the constructor also passes to
 * fn_80073820 (name inferred). */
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

NpcKnuckles::NpcKnuckles() : Npc(2, CHARACTER_KNUCKLES, s_name, MISSION_HERO) {
    SetRadius(s_radius);
    fn_80073820(s_radius);
}

NpcKnuckles::~NpcKnuckles() {}

/* The NPC must be owned by a shared pointer and its m_self must refer to it (Create sets it), or
 * the cast gives an empty pointer that the task constructors then read. The watch task
 * (m_watchTask) is created under task root 7 and the named task (m_rootTask) under root
 * 13. The wait task and the controller are created under the watch task; the collision, executer,
 *     motion, attack, effect and sound tasks under the named task. The named task must be
 *     allocated, because its name is stored at once, and the controller and the executer must have
 *     registered themselves in m_controller and m_executer, because the factory setters at the end
 *     call them. The results of the other creators (the motion and sound creators, for example) are
 *     not used. */
void NpcKnuckles::Initialize() {
    boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(m_self.lock());

    m_watchTask = fn_80075E30(TaskManager::Instance()->GetTaskRoot(7), npc);
    m_rootTask = new Task(TaskManager::Instance()->GetTaskRoot(13));
    m_rootTask->m_name = s_name;
    fn_800B8310(m_watchTask, m_self);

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
    fn_8007398C();
}

/* Only when Create returns a non-null pointer, the NPC is passed to NpcManager::Register with the
 * character manager, its controller is asked for control 2 and its input is given index 1. The
 * controller's ChangeControl asks its factory for the control with that id and installs it only
 * when the factory returns one, so the request does not guarantee a change of control. */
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
