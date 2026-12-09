#ifndef GAME_NPC_H
#define GAME_NPC_H

#include "Game/PlayerBase.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Npc {

/* Player::Npc::Npc (class name from RTTI, with CharInfo, Player::PlayerObject and
 * Player::PlayerBase as its bases). This is a view: only the methods that the SET_CHARACTOR
 * gadget, the HintController file, NpcControlFlyType and fn_801F42C8 call are declared. They are
 * defined with the class elsewhere and named after their addresses; each one reaches the object
 * that the pointer at 0x290 refers to. That member, its type and the class's full size are not
 * recovered. */
class Npc : public PlayerBase {
  public:
    /* Returns UnkBitFlags_80014E04::Test(0), called with the pointer at 0x290 as the flags
     * object (behaviour inferred from its body; bool inferred from the caller, which tests the
     * low byte). */
    bool fn_80073708();
    /* Stores value in the float at 0x10 of the object at 0x290; when the word at 0x64 is 0xD it
     * stores 0.0f instead (behaviour inferred from its body). */
    void fn_80073770(float value);
    /* Stores value in the float at 0xC of the object at 0x290 (behaviour inferred from its
     * body). */
    void fn_80073838(float value);
    /* Return the word at 0x4 (fn_80073A08) and at 0x18 (fn_800736FC) of the object that the
     * pointer at 0x290 refers to (behaviour from their bodies; the int returns are inferred: the
     * HintController file passes the first to fn_801FAAC4 and compares the second as signed). */
    int fn_80073A08();
    int fn_800736FC();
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
    /* Called from FlyTypeExecuter's Update (behaviour not recovered). The caller ignores any
     * result, so the void return is inferred. */
    void fn_80073AD0();
    /* Unrecovered methods called by Player::Npc::DoomsEye::MotionImpl (signatures inferred from
     * calls at USA 0x801ED07C, 0x801ED0D0, 0x801ED0EC). */
    Fn8040Vector3 fn_8007378C();
    Fn8040Matrix34 fn_80073844();
    float fn_80073908();
};
/* Checks only the declared view (the PlayerBase part); the full size is unknown. */
CHECK_SIZEOF(Npc, 0x290);

} // namespace Npc
} // namespace Player

#endif
