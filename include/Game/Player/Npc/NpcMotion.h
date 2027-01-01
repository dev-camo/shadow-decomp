#ifndef GAME_PLAYER_NPC_NPCMOTION_H
#define GAME_PLAYER_NPC_NPCMOTION_H

#include "Game/Player/Npc/Npc.h"
#include "Game/Player/PlayerMotion.h"
#include "layout_check.h"

class MotionBinding;

namespace Player {
namespace Npc {

/* Player::Npc::NpcMotion (class name from RTTI): the base of the NPCs' motions, with the parts that
 * do not depend on the character. The names of the functions are inferred. A derived class makes
 * its models in Setup and has a table that says which motions and functions belong to which
 * PlayerMotion::State. */
class NpcMotion : public PlayerMotion {
  public:
    NpcMotion(Task *parent, const boost::shared_ptr<Npc> &owner);
    virtual ~NpcMotion();

    /* Makes the models and the motion control. The character's resources have to be loaded. */
    virtual void Setup() = 0;

    /* Gives the nodes their matrices. For each PlayerMotion::Node, nodeIds has the node of the
     * motion control, or -1 for m_effectMatrix, or -2 for m_playerMatrix. A node that the motion
     * control does not have gets no matrix. */
    void SetNodes(const int *nodeIds);

    /* Calls Setup and returns true once the character's resources are loaded. The motion of a state
     * that was set before that starts then. */
    bool TrySetup();

    /* Shows or hides the models: they are hidden together with the character, and in every second
     * update while it has the status bit InvincibleForTime. Returns true if they are shown. */
    bool UpdateVisibility();

    /* The two halves of an update, before and after the step of the motion control. The first one
     * brings the motion to the character, with its root at offset from the character's position.
     * The second one takes the character to where the motion has moved the root, stores the way in
     * m_rootMove and passes on the events of the motion. */
    void SyncBeforeStep(const Vector3 &offset);
    void SyncAfterStep(const Vector3 &offset);

    /* Make and delete a model that moves with the motion control work. CreateModel clones the clump
     * that the character's archive has as file number index, puts the clone into its world and
     * gives it the material parameters of the owner's motion. It returns null without work or
     * without the file. DestroyModel accepts null. The North American Xbox release passes owner by
     * reference (0xADC20). */
    static void DestroyModel(MotionBinding *model);
    static MotionBinding *CreateModel(const boost::shared_ptr<PlayerBase> &owner,
                                      _stMtnPlayWork *work, int resourceKey, int index);

    /* 0x458 */ boost::shared_ptr<Npc> m_npcOwner;
};
CHECK_SIZEOF_GC(NpcMotion, 0x460);
CHECK_OFFSETOF_GC(NpcMotion, m_npcOwner, 0x458);

namespace Sonic {
/* Creates Sonic's motion task for owner under parent and returns it, or null when the allocation
 * fails (name inferred; a 0x488-byte class derived from NpcMotion, whose vtable at USA (GUPE8P)
 * 0x8051FBB8 the inlined constructor stores; result type inferred, NpcSonic and BossSonic ignore
 * it). */
NpcMotion *CreateMotion(Task *parent, const boost::shared_ptr<Npc> &owner);
} // namespace Sonic

} // namespace Npc
} // namespace Player

#endif
