#ifndef GAME_BOSSSONIC_H
#define GAME_BOSSSONIC_H

#include "Game/PlayerTargetBase.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class Target;
class Task;

namespace Player {

class Executer;

namespace Control {
class Factory;
}

namespace Npc {

class Npc;

namespace BossSonic {
struct BossSonicWork;
class SubControlDodge;
class SubControlJump;

/* Create a Player::Npc::BossSonic::SubControlJump task (Game/BossSonicSubControlJump.cpp) under
 * the character's controller, with a homing target or without one (names inferred). The task
 * stores itself in *slot while it runs when *slot is null, and clears it when it ends; slot may be
 * null. work must hold the character (m_npc must not have expired). The caller ignores the result
 * (void inferred). */
void CreateSubControlJump(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work,
                          const boost::weak_ptr<Target> &target);
void CreateSubControlJump(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work);
/* Creates a Player::Npc::BossSonic::SubControlDodge task (Game/BossSonicSubControlDodge.cpp)
 * under the character's controller; slot and work as for CreateSubControlJump (name inferred). The
 * caller ignores the result (void inferred). */
void CreateSubControlDodge(SubControlDodge **slot, const boost::shared_ptr<BossSonicWork> &work);
/* Creates Boss Sonic's executer task (a Player::Executer subclass, 0x60 bytes) for npc and work
 * under parent and returns it, or null when the allocation fails; BossSonic ignores it (name
 * inferred). */
Executer *CreateExecuter(Task *parent, const boost::shared_ptr<Npc> &npc,
                         const boost::shared_ptr<BossSonicWork> &work);
/* Returns a new Player::Npc::BossSonic::SonicTypeControl (class name from RTTI; a 0x14-byte
 * Player::Control::Factory) for npc and work, or a null shared pointer when the allocation fails
 * (name inferred). */
boost::shared_ptr<Control::Factory>
CreateControlFactory(const boost::shared_ptr<Npc> &npc,
                     const boost::shared_ptr<BossSonicWork> &work);
} // namespace BossSonic

/* The 0x18-byte object that BossSonicTarget's constructor creates (placeholder name after its
 * constructor at USA (GUPE8P) 0x80295DA8). Defined in Game/fn_80295834.cpp with
 * BossSonicTarget. */
struct UnkObject_80295DA8;

/* Player::Npc::BossSonicTarget (class name from RTTI): the target object of Boss Sonic, 0x1C
 * bytes. Its vtable (USA 0x8055276C) overrides UnkSlot1 and UnkSlot8 (0x8029585C and
 * 0x80295834). Defined in Game/fn_80295834.cpp. */
class BossSonicTarget : public PlayerTargetBase {
  public:
    /* The allocation of the object at 0x18 must succeed: the constructor passes it straight to
     * 0x80295C68, which stores through it (USA 0x802959DC). */
    explicit BossSonicTarget(const boost::shared_ptr<Npc> &npc);
    virtual ~BossSonicTarget();

    virtual void UnkSlot1();
    virtual boost::weak_ptr<Target> UnkSlot8();

  private:
    /* Copying is disabled: owns a scoped_ptr. Declared and not defined. */
    BossSonicTarget(const BossSonicTarget &);
    BossSonicTarget &operator=(const BossSonicTarget &);

    /* Created by the constructor (USA 0x802959B8) and deleted by the destructor. */
    /* 0x18 */ boost::scoped_ptr<UnkObject_80295DA8> field_0x18;
};
CHECK_SIZEOF(BossSonicTarget, 0x1C);

} // namespace Npc
} // namespace Player

#endif
