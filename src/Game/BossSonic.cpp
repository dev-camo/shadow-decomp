#include "Game/BossSonic.h"

#include "Game/BossSonicControlRestart.h"
#include "Game/Npc.h"
#include "Game/NpcManage.h"
#include "Game/NpcMotion.h"
#include "Game/NpcSonicType.h"
#include "Game/NpcSound.h"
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
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The character name (name inferred), used for the constructor and the task name. */
static const char s_name[] = "BossSonic";

/* The value that the constructor stores in the float at 0x274 and passes to fn_80073820 (name
 * inferred).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown way the original
 * initialises this float at startup, as in Game/NpcSonic.cpp. The original's static initialiser
 * (USA (GUPE8P) 0x80294988) stores it to .sbss. Revisit when the original initialiser expression
 * is found. */
static const float s_startValue = UnkStartupFloat_800E2570(5.0f).value;
/* The value that the constructor passes to fn_80073838 (name inferred; set up like
 * s_startValue). */
static const float s_value2 = UnkStartupFloat_800E2570(13000.0f).value;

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
    virtual void fn_80079AB0();

    /* Allocates the boss, points its weak pointer at 0x260 at it and gives it target (name
     * inferred). The allocation is unchecked: the shared pointer takes a null pointer when it
     * fails, and the next statement then reads through it. */
    static boost::shared_ptr<Npc> Create(const boost::shared_ptr<CharInfo> &target);

    /* Creates the work for self, stores target in it and creates the tasks. self must own this
     * boss. The allocation is unchecked: when it fails m_work holds a null pointer and the next
     * statement stores through it. */
    void fn_802940BC(const boost::shared_ptr<BossSonic> &self,
                     const boost::shared_ptr<CharInfo> &target);

    /* 0x294 */ boost::shared_ptr<BossSonicWork> m_work;
};
CHECK_OFFSETOF(BossSonic, m_work, 0x294);
CHECK_SIZEOF(BossSonic, 0x29C);

boost::shared_ptr<Npc> BossSonic::Create(const boost::shared_ptr<CharInfo> &target) {
    boost::shared_ptr<BossSonic> boss = boost::shared_ptr<BossSonic>(new BossSonic);
    boss->field_0x260 = boss;
    boss->fn_802940BC(boss, target);
    return boss;
}

BossSonic::BossSonic() : Npc(3, CHARACTER_BOSS_SONIC, s_name, MISSION_HERO) {
    field_0x5C = 3;
    field_0x274 = s_startValue;
    fn_80073820(s_startValue);
    fn_80073838(s_value2);
}

BossSonic::~BossSonic() {}

void BossSonic::fn_802940BC(const boost::shared_ptr<BossSonic> &self,
                            const boost::shared_ptr<CharInfo> &target) {
    m_work = boost::shared_ptr<BossSonicWork>(new BossSonicWork(self));
    m_work->field_0x20 = target;
    fn_80079AB0();
}

/* As NpcSonic's, with Boss Sonic's target, executer and control factory; the executer and the
 * control factory also receive the work. The boss must be owned by a shared pointer and its weak
 * pointer at 0x260 must refer to it (Create sets it), and m_work must be set (fn_802940BC creates
 * it first). The named task must be
 * allocated, because its name is stored at once, and the controller and the executer must have
 * registered themselves at 0x224 and 0x22C, because the factory setters at the end call them. */
void BossSonic::fn_80079AB0() {
    boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(field_0x260.lock());

    field_0x268 = fn_80075E30(UnkTaskManager_8001C4F8::Instance()->GetLayer(7), npc);
    field_0x26C = new Task(UnkTaskManager_8001C4F8::Instance()->GetLayer(13));
    field_0x26C->m_name = s_name;
    fn_800B8310(field_0x268, field_0x260);

    PlayerBase::fn_80079AB0();

    field_0x24C = new BossSonicTarget(npc);
    new Controller(field_0x268, npc);
    fn_80094088(field_0x26C, npc);
    fn_80338F9C(field_0x26C, npc, m_work);
    fn_8006C0B0(field_0x26C, npc);
    new Attack(field_0x26C, npc);
    new Effect(field_0x26C, npc);
    fn_802DB7CC(field_0x26C, npc);
    field_0x248 = new UnkObject_80095BD4(npc);
    field_0x224->fn_8009EBC8(fn_802951EC(npc, m_work));
    field_0x22C->fn_800A8078(fn_80295DE4(npc));
    fn_8007398C();
    fn_80073770(0.0f);
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player

/* Only when Create returns a non-null pointer, the boss is passed to fn_80074D94 with the
 * character manager, its controller is asked for control 2 and fn_8006F8D0's object is given
 * index 1, as for the other NPCs. */
boost::weak_ptr<CharInfo> fn_80293C98(const boost::shared_ptr<CharInfo> &character) {
    boost::shared_ptr<Player::Npc::Npc> npc = Player::Npc::BossSonic::BossSonic::Create(character);
    if (npc) {
        fn_80074D94(UnkManager_8006F754::Instance(), npc);
        npc->field_0x224->fn_8009EBA4(Player::Control::InitializeArgs(2));
        fn_8006F8D0(npc.get())->fn_800A871C(1);
    }
    return npc;
}
