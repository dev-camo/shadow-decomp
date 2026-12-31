#ifndef GAME_PLAYER_NPC_NPCHAND_H
#define GAME_PLAYER_NPC_NPCHAND_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <vector>

struct MaterialParam;

namespace Player {
namespace Npc {

class Npc;

/* The hidden part of NpcHand, defined in NpcHand.cpp (name inferred). */
class NpcHandImpl;

/* Player::Npc::NpcHand (class name and Task base from RTTI): the models of an NPC's hands. They
 * come in pairs, between which the states of the motion choose; the selected pair is shown and
 * follows the motion. The motion tasks of most NPCs create it under themselves. The method names
 * are inferred from the bodies in NpcHandImpl, to which the methods forward. They do so without a
 * check: m_impl is null when its allocation fails, so it must succeed. */
class NpcHand : public Task {
  public:
    /* Stores the task name "NpcHand" and creates m_impl for owner (0x80070DF0). */
    NpcHand(Task *parent, const boost::shared_ptr<Npc> &owner);
    virtual ~NpcHand();
    virtual void Update(float dt);

    /* Takes the selected pair out of its RenderWare world. The motion's Hide calls it. A pair must
     * be loaded. */
    void Hide();
    /* Puts the selected pair into its RenderWare world unless it is there already. The motion's
     * Show calls it. A pair must be loaded. */
    void Show();
    /* Replaces the pairs by count new ones, whose ids stand in idPairs, and gives them parameters.
     * None of them is shown until SelectPair. Every id must be the one of a loaded clump of
     * resourceKey, because SetClumpMaterialParam goes through what ResourceManager::GetData returns
     * without a check. */
    void Load(int resourceKey, const int (*idPairs)[2], int count, MaterialParam *parameters);
    /* Shows the pair with this index instead of the selected one. An index that is too high is
     * ignored. The comparison is signed (0x80071344), so a negative index leads outside the pairs.
     * The motions pass the handPair of the state that they change to. */
    void SelectPair(int pairIndex);
    /* Appends the two clumps of the selected pair to objects. A pair must be loaded. */
    void CollectClumps(std::vector<void *> &objects);

  private:
    /* 0x28 */ boost::scoped_ptr<NpcHandImpl> m_impl;
    /* 0x2C: not written by the constructor or destructor (meaning unknown). */
    /* 0x2C */ u8 field_0x2C[4];
};
CHECK_SIZEOF(NpcHand, 0x30);

} // namespace Npc
} // namespace Player

#endif
