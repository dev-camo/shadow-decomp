#ifndef GAME_NPCHAND_H
#define GAME_NPCHAND_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <vector>

struct Unk801A35ACParameters;
class UnkNpcHandImpl_80071508;

namespace Player {
namespace Npc {

class Npc;

/* Player::Npc::NpcHand (class name from RTTI, base Task): a task that loads and updates pairs of
 * hand clumps for an NPC's motion (defined in Game/NpcHand.cpp; purpose inferred from the class
 * name and the model loads); motion tasks such as Espio's create it under themselves. The vtable
 * (USA (GUPE8P) 0x8051FD84) holds the destructor and Update. The methods other than the
 * constructor and destructor forward to the object at 0x28 without checking it: the constructor
 * stores a null pointer there when that object's allocation fails, so they require a successful
 * allocation. */
class NpcHand : public Task {
  public:
    /* Stores the task name "NpcHand" and creates the object at 0x28 for owner (0x80070DF0). */
    NpcHand(Task *parent, const boost::shared_ptr<Npc> &owner);
    virtual ~NpcHand();
    virtual void Update(float dt);

    /* Removes the current pair's clumps from their RenderWare world if attached (called by the
     * motion's UnkSlot14). Requires at least one loaded pair and a valid current index. */
    void fn_80070C40();
    /* Attaches the current pair's clumps to their RenderWare world if not already attached (called
     * by the motion's UnkSlot13). Requires at least one loaded pair and a valid current index. */
    void fn_80070C64();
    /* Loads the models: for each of the count pairs of ids, looks both up with resourceKey through
     * UnkResourceManager_800122D4::GetData and passes each result straight to fn_80038198 with
     * parameters (0x80071260, 0x8007126C), which traverses it as a clump: every id must name a
     * loaded clump. Parameter names inferred from the body at 0x800711D4. */
    void fn_80070C88(int resourceKey, const int (*idPairs)[2], int count,
                     Unk801A35ACParameters *parameters);
    /* Makes pairIndex the current pair (body at 0x80071324; name inferred): an index at or above
     * the number of loaded pairs is ignored, but the signed comparison at 0x80071344 lets a
     * negative index through, which then indexes outside the pairs; callers must pass
     * 0 <= pairIndex < count. The motions pass the 0xC word of the motion state they switch to. */
    void fn_80070CAC(int pairIndex);
    /* Appends the current pair's two objects to objects (inferred from the push_back at
     * 0x800713D8). It indexes the current pair without a bounds check, so fn_80070C88 must have
     * loaded at least one pair and the current index must be valid. */
    void fn_80070CD0(std::vector<void *> &objects);

  private:
    /* 0x28 */ boost::scoped_ptr<UnkNpcHandImpl_80071508> m_impl;
    /* 0x2C: not written by the constructor or destructor (meaning unknown). */
    /* 0x2C */ u8 field_0x2C[4];
};
CHECK_SIZEOF(NpcHand, 0x30);

} // namespace Npc
} // namespace Player

#endif
