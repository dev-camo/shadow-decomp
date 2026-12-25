#ifndef GAME_NPCMOTION_H
#define GAME_NPCMOTION_H

#include "Game/Npc.h"
#include "Game/PlayerMotion.h"
#include "layout_check.h"

class MotionBinding;

namespace Player {
namespace Npc {

/* Player::Npc::NpcMotion (class name from RTTI, base Player::PlayerMotion): 0x460 bytes, defined
 * in Game/NpcMotion.cpp. Method names are inferred from their bodies. Derived NPC motion tasks
 * share inferred PreUpdate/PostUpdate state handlers; the state numbers are those that player
 * behaviours pass to fn_8006CB7C, for example 7 from Jump for a jump sideways or backwards, 12
 * from HomingAttack and SpinDash, and 41 from Damage. */
class NpcMotion : public PlayerMotion {
  public:
    NpcMotion(Task *parent, const boost::shared_ptr<Npc> &owner);
    virtual ~NpcMotion();
    virtual void Setup() = 0;

    void SetNodes(const int *nodeIds);
    bool TrySetup();
    bool UpdateVisibility();
    void SyncBeforeStep(const Vector3 &vec);
    void SyncAfterStep(const Vector3 &vec);

    /* Model helpers used by the derived motions (signatures and names inferred from bodies). */
    static void DestroyModel(MotionBinding *model);
    static MotionBinding *CreateModel(boost::shared_ptr<PlayerBase> owner, _stMtnPlayWork *work,
                                      int resourceKey, int index);

    /* 0x458 */ boost::shared_ptr<Npc> m_npcOwner;
};
CHECK_SIZEOF(NpcMotion, 0x460);
CHECK_OFFSETOF(NpcMotion, m_npcOwner, 0x458);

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
