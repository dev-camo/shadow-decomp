#include "Game/NpcEggMonitor.h"

#include "Game/EggMonitorMotion.h"
#include "Game/FlyTypeExecuter.h"
#include "Game/Npc.h"
#include "Game/NpcFlyType.h"
#include "Game/NpcManage.h"
#include "Game/NpcSound.h"
#include "Game/NpcTarget.h"
#include "Game/NpcWatch.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerCharaColliMove.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerController.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerWatch.h"
#include "Game/Task.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_8006F754.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/shared_ptr.hpp"

/* The character name (name inferred). The original has one "EggMonitor" (USA (GUPE8P) 0x804EE838),
 * before the RTTI names in .rodata, for both the constructor and the task name; a string literal
 * would be placed after them. */
static const char s_name[] = "EggMonitor";

/* The value that the constructor stores in the float at 0x274 (s_startValue) and the one it passes
 * to fn_80073820 (s_stateValue) (names inferred).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown way the original
 * initialises these floats at startup. The original's static initialiser (USA (GUPE8P) 0x80210AC4)
 * stores both to .sbss; a constant initialiser would give initialised data and no store. As in
 * Game/CameraModeLookFront.cpp, each float itself is a plain const float, so the constructor loads
 * each once, before the vtable store. Revisit when the original initialiser expression is found. */
static const float s_startValue = UnkStartupFloat_800E2570(5.0f).value;
static const float s_stateValue = UnkStartupFloat_800E2570(2.0f).value;

namespace Player {
namespace Npc {
namespace EggMonitor {

/* Player::Npc::EggMonitor::NpcEggMonitor (class name from RTTI, with Player::Npc::Npc as its
 * base): EggMonitor as a non-player character. It adds no members; its own functions build the NPC's
 * tasks. */
class NpcEggMonitor : public Npc {
  public:
    NpcEggMonitor();
    virtual ~NpcEggMonitor();
    /* Creates the NPC's tasks and passes the NPC to them (slot name kept from PlayerBase). */
    virtual void fn_80079AB0();

    /* Allocates the NPC, points its weak pointer at 0x260 at it and creates its tasks (name
     * inferred). The allocation is unchecked: the shared pointer takes a null pointer when it
     * fails, and the next statement then reads through it. */
    static boost::shared_ptr<Npc> Create();
};

boost::shared_ptr<Npc> NpcEggMonitor::Create() {
    boost::shared_ptr<Npc> npc = boost::shared_ptr<Npc>(new NpcEggMonitor);
    npc->field_0x260 = npc;
    npc->fn_80079AB0();
    return npc;
}

/* When the word at 0xA8 of lbl_8057D6A0 is 402 (meaning unknown), the NPC belongs to the hero
 * mission instead of the dark one. */
NpcEggMonitor::NpcEggMonitor() : Npc(2, CHARACTER_EGG_MONITOR, s_name, MISSION_DARK) {
    field_0x274 = s_startValue;
    fn_80073820(s_stateValue);
    if (lbl_8057D6A0.field_0xA8.field_0x0 == 402) {
        fn_80073A14(MISSION_HERO);
    }
}

NpcEggMonitor::~NpcEggMonitor() {}

/* The NPC must be owned by a shared pointer and its weak pointer at 0x260 must refer to it (Create
 * sets it), or the cast gives an empty pointer that the task constructors then read. The watch task
 * at 0x268 is created under task layer 7 and the named task at 0x26C under layer 13. The wait task
 * and the controller are created under the watch task; the collision, executer, motion, attack,
 * effect and sound tasks under the named task. The named task must be allocated, because its name
 * is stored at once, and the controller and the executer must have registered themselves at 0x224
 * and 0x22C, because the factory setters at the end call them. The results of the other creators
 * (the motion and sound creators, for example) are not used. */
void NpcEggMonitor::fn_80079AB0() {
    boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(field_0x260.lock());

    field_0x268 = fn_80075E30(UnkTaskManager_8001C4F8::Instance()->GetLayer(7), npc);
    field_0x26C = new Task(UnkTaskManager_8001C4F8::Instance()->GetLayer(13));
    field_0x26C->m_name = s_name;
    fn_800B8310(field_0x268, field_0x260);

    PlayerBase::fn_80079AB0();

    field_0x24C = new NpcTarget(npc);
    new Controller(field_0x268, npc);
    fn_80094088(field_0x26C, npc);
    fn_801EC2B8(field_0x26C, npc);
    fn_801FD67C(field_0x26C, npc);
    new Attack(field_0x26C, npc);
    new Effect(field_0x26C, npc);
    fn_802DB6F4(field_0x26C, npc);
    field_0x248 = new UnkObject_80095BD4(npc);
    field_0x224->fn_8009EBC8(fn_8029642C(npc));
    field_0x22C->fn_800A8078(fn_80296A90(npc));
    fn_8007398C();
}

} // namespace EggMonitor
} // namespace Npc
} // namespace Player

/* Only when Create returns a non-null pointer, the NPC is passed to fn_80074D94 with the character
 * manager, its controller is asked for control 2 and fn_8006F8D0's object is given index 1. The
 * controller's fn_8009F398 asks its factory for the control with that id and installs it only when
 * the factory returns one, so the request does not guarantee a change of control. */
boost::weak_ptr<CharInfo> fn_802102C4() {
    boost::shared_ptr<Player::Npc::Npc> npc = Player::Npc::EggMonitor::NpcEggMonitor::Create();
    if (npc) {
        fn_80074D94(UnkManager_8006F754::Instance(), npc);
        npc->field_0x224->fn_8009EBA4(Player::Control::InitializeArgs(2));
        fn_8006F8D0(npc.get())->fn_800A871C(1);
    }
    return npc;
}
