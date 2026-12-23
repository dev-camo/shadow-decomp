#ifndef GAME_NPC_H
#define GAME_NPC_H

#include "Game/PlayerBase.h"
#include "Game/UnkMissionType.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Npc {

/* The 0x24-byte object that Player::Npc::Npc owns at 0x290 (placeholder name; constructor at USA
 * 0x800745C8, destructor at USA 0x80074578). Declared incomplete: the Npc methods below reach its
 * words and floats. */
class UnkNpcState_800745C8;

/* Player::Npc::Npc (class name from RTTI, with CharInfo, Player::PlayerObject and
 * Player::PlayerBase as its bases), 0x294 bytes: each NPC file allocates 0x294 bytes for its
 * class, which adds no members. Only the methods that the NPC files, the SET_CHARACTOR gadget,
 * the HintController file, NpcControlFlyType and fn_801F42C8 call are declared. They are defined
 * in Game/Npc.cpp and named after their addresses; most reach the object at 0x290. */
class Npc : public PlayerBase {
  public:
    /* USA 0x800742FC: passes arg0, character and name to PlayerBase's constructor (fn_80079F04),
     * then creates the object at 0x290 for the mission that the NPC belongs to
     * (UnkNpcState_800745C8::UnkNpcState_800745C8). Its 13 callers pass 2 or 3 as arg0. The 12 NPC
     * files that fn_80076218 dispatches to pass the character for which it calls them; the 13th
     * caller is BossSonic (parameter names and types inferred). */
    Npc(int arg0, UnkCharacterId character, const char *name, UnkMissionType type);
    /* USA 0x80074224: destroys the member at 0x290 (boost::scoped_ptr<UnkNpcState_800745C8>
     * destructor at USA 0x8007428C), then the PlayerBase part. */
    virtual ~Npc();
    /* The overrides of CharInfo's flags in each NPC's vtable (USA (GUPE8P) 0x800735D0-0x800735F0):
     * the first three return true, the last two false. */
    virtual bool fn_80078B2C() {
        return true;
    }
    virtual bool fn_80078B34() {
        return true;
    }
    virtual bool fn_80078B3C() {
        return true;
    }
    virtual bool fn_80078B44() {
        return false;
    }
    virtual bool fn_80078B4C() {
        return false;
    }
    /* Npc's implementations of PlayerBase's pure virtual functions (named after their USA
     * addresses; defined in Game/Npc.cpp). */
    virtual void fn_80073AA8();
    virtual void fn_80073A80();
    virtual bool fn_80073A20();

    /* Stores value in the float at 0x14 of the object at 0x290 (behaviour from its body; the
     * value that fn_80073814 returns). */
    void fn_80073820(float value);
    /* Stores 1.0f in the float at 0x8 of the object at 0x290, then calls fn_80073964 (behaviour
     * from its body). */
    void fn_8007398C();
    /* Returns UnkBitFlags_80014E04::Test(0), called with the pointer at 0x290 as the flags
     * object (behaviour inferred from its body; bool inferred from the caller, which tests the
     * low byte). */
    bool fn_80073708();
    /* Returns whether the signed word at 0x18 of the object at 0x290 is greater than zero
     * (behaviour from its body; unchecked non-null pointer at 0x290). */
    bool fn_800736E4();
    /* Sets (enable != 0) or clears (enable == 0) bit 0 of the flag word at 0x0 of the object at
     * 0x290 (behaviour from its body; unchecked non-null pointer at 0x290). */
    void fn_80073730(bool enable);
    /* Stores value in the float at 0x10 of the object at 0x290; when the word at 0x64 is 0xD it
     * stores 0.0f instead (behaviour inferred from its body). */
    void fn_80073770(float value);
    /* Stores value in the float at 0xC of the object at 0x290 (behaviour inferred from its
     * body). */
    void fn_80073838(float value);
    /* Return the mission that the NPC belongs to (fn_80073A08) and the word at 0x18 (fn_800736FC)
     * of the object that the pointer at 0x290 refers to (behaviour from their bodies). The mission
     * manager's slots and the selected mission are compared with the first; the second is an int
     * because the HintController file compares it as signed. */
    UnkMissionType fn_80073A08();
    int fn_800736FC();
    /* Stores the mission that fn_80073A08 returns (behaviour from its body; unchecked non-null
     * pointer at 0x290). */
    void fn_80073A14(UnkMissionType type);
    /* Stores target in the weak pointer at 0x1C of the object at 0x290 and sets bit 3 of its flag
     * word at 0x0 (behaviour from its body; unchecked non-null pointer at 0x290). */
    void fn_80073664(const boost::weak_ptr<PlayerBase> &target);
    /* Returns a copy of the weak pointer at 0x1C of the object at 0x290 (behaviour from its body;
     * unchecked non-null pointer at 0x290). NpcControlFlyType and fn_801F42C8 lock the result into
     * a shared pointer to a player that the NPC follows (purpose inferred); fn_801F42C8 and
     * NpcControlFlyType's fn_801F32B4 call it only while fn_80073708 holds, NpcControlFlyType's
     * fn_801F34EC without that test. */
    boost::weak_ptr<PlayerBase> fn_8007363C();
    /* Returns the float at 0xC of the object at 0x290, which fn_80073838 stores (behaviour from its
     * body). fn_801F42C8 compares squared distances with its square. */
    float fn_8007382C();
    /* Returns the float at 0x14 of the object at 0x290 (behaviour from its body; unchecked
     * non-null pointer at 0x290). */
    float fn_80073814();
    /* fn_80073914 returns UnkBitFlags_80014E04::Test(2), fn_8007393C calls Reset(2) and
     * fn_80073964 calls Set(2), with the pointer at 0x290 as the flags object (behaviour from
     * their bodies; bool inferred from fn_801F42C8, which tests the low byte). */
    bool fn_80073914();
    void fn_8007393C();
    void fn_80073964();
    /* fn_800739B8 returns UnkBitFlags_80014E04::Test(4) and fn_800739E0 calls Set(4) on the
     * object at 0x290 (behaviour from their bodies; unchecked non-null pointer at 0x290). */
    bool fn_800739B8();
    void fn_800739E0();
    /* Called from FlyTypeExecuter's Update (defined in Game/Npc.cpp): switches the executer's
     * behaviour between 0x23 and 0 based on fn_80073A20(); moves field_0x290->field_0x8 toward
     * 1.0f (by dt / 0.1f, then returns) while bit 2 is set and toward 0.0f otherwise; and while
     * bit 0 is clear, checks the nearest character via fn_800A8A7C/fn_8007435C and activates the
     * mission/flag state when it qualifies. */
    void fn_80073AD0();
    /* Defined in Game/Npc.cpp; called by Player::Npc::DoomsEye::MotionImpl (fn_8007378C applies
     * m_rotation.y/x/z to the matrix at 0x198 and multiplies by (0, -fn_80073814(), 0),
     * fn_80073844 builds a scaled transform matrix from field_0x290->field_0x8, and fn_80073908
     * returns field_0x290->field_0x8). */
    Vector3 fn_8007378C();
    Matrix34 fn_80073844();
    float fn_80073908();

    /* 0x290 */ boost::scoped_ptr<UnkNpcState_800745C8> field_0x290;
};
CHECK_SIZEOF(Npc, 0x294);

} // namespace Npc
} // namespace Player

/* Creates a Player::Npc::BossSonic::BossSonic (0x29C bytes, through fn_802944D4) for character.
 * When that succeeds it registers the NPC with UnkManager_8006F754 (fn_80074D94), passes an
 * InitializeArgs of type 2 to the controller at 0x224 and calls fn_800A871C with 1 on the object
 * that fn_8006F8D0 returns for it. Returns the NPC as a weak character pointer (behaviour inferred
 * from 0x80293C98). The parameter type is inferred from the only caller, in DiablonSetData.cpp; a
 * const reference and a by-value parameter look the same there. */
extern "C" boost::weak_ptr<CharInfo> fn_80293C98(const boost::shared_ptr<CharInfo> &character);

#endif
