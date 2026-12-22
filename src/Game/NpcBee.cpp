#include "Game/NpcBee.h"

#include "Game/BeeMotion.h"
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
#include "Game/UnkManager_8006F754.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/shared_ptr.hpp"

/* The character name (name inferred). The original has one "Bee" (USA (GUPE8P) 0x805F6C18) for
 * both the constructor and the task name, a 4-byte object in .sdata2, where a string literal would
 * not be placed. */
static const char s_name[] = "Bee";

/* The value that the constructor stores in the float at 0x274 (s_startValue) and the one it passes
 * to fn_80073820 (s_stateValue) (names inferred).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown way the original
 * initialises these floats at startup. The original's static initialiser (USA (GUPE8P) 0x80218FBC)
 * stores both to .sbss; a constant initialiser would give initialised data and no store. As in
 * Game/CameraModeLookFront.cpp, each float itself is a plain const float, so the constructor loads
 * each once, before the vtable store. Revisit when the original initialiser expression is found. */
static const float s_startValue = UnkStartupFloat_800E2570(3.5f).value;
static const float s_stateValue = UnkStartupFloat_800E2570(2.0f).value;

namespace Player {
namespace Npc {
namespace Bee {

/* Player::Npc::Bee::NpcBee (class name from RTTI, with Player::Npc::Npc as its base): Bee as a
 * non-player character. It adds no members; its own functions build the NPC's tasks. */
class NpcBee : public Npc {
  public:
    NpcBee();
    virtual ~NpcBee();
    /* Creates the NPC's tasks and passes the NPC to them (slot name kept from PlayerBase). */
    virtual void fn_80079AB0();

    /* Allocates the NPC, points its weak pointer at 0x260 at it and creates its tasks (name
     * inferred). The allocation is unchecked: the shared pointer takes a null pointer when it
     * fails, and the next statement then reads through it. */
    static boost::shared_ptr<Npc> Create();
};

boost::shared_ptr<Npc> NpcBee::Create() {
    boost::shared_ptr<Npc> npc = boost::shared_ptr<Npc>(new NpcBee);
    npc->field_0x260 = npc;
    npc->fn_80079AB0();
    return npc;
}

NpcBee::NpcBee() : Npc(2, CHARACTER_CHARMY, s_name, MISSION_HERO) {
    field_0x274 = s_startValue;
    fn_80073820(s_stateValue);
}

NpcBee::~NpcBee() {}

/* The NPC must be owned by a shared pointer and its weak pointer at 0x260 must refer to it (Create
 * sets it), or the cast gives an empty pointer that the task constructors then read. The watch task
 * at 0x268 is created under task layer 7 and the named task at 0x26C under layer 13. The wait task
 * and the controller are created under the watch task; the collision, executer, motion, attack,
 * effect and sound tasks under the named task. The named task must be allocated, because its name
 * is stored at once, and the controller and the executer must have registered themselves at 0x224
 * and 0x22C, because the factory setters at the end call them. The results of the other creators
 * (the motion and sound creators, for example) are not used. */
void NpcBee::fn_80079AB0() {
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
    fn_80218FD0(field_0x26C, npc);
    new Attack(field_0x26C, npc);
    new Effect(field_0x26C, npc);
    fn_802DB6AC(field_0x26C, npc);
    field_0x248 = new UnkObject_80095BD4(npc);
    field_0x224->fn_8009EBC8(fn_8029642C(npc));
    field_0x22C->fn_800A8078(fn_80296A90(npc));
    fn_8007398C();
}

} // namespace Bee
} // namespace Npc
} // namespace Player

/* Only when Create returns a non-null pointer, the NPC is passed to fn_80074D94 with the character
 * manager, its controller is asked for control 2 and fn_8006F8D0's object is given index 1. The
 * controller's fn_8009F398 asks its factory for the control with that id and installs it only when
 * the factory returns one, so the request does not guarantee a change of control. */
boost::weak_ptr<CharInfo> fn_802187E4() {
    boost::shared_ptr<Player::Npc::Npc> npc = Player::Npc::Bee::NpcBee::Create();
    if (npc) {
        fn_80074D94(UnkManager_8006F754::Instance(), npc);
        npc->field_0x224->fn_8009EBA4(Player::Control::InitializeArgs(2));
        fn_8006F8D0(npc.get())->fn_800A871C(1);
    }
    return npc;
}
