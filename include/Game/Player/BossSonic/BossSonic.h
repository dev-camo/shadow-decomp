#ifndef GAME_PLAYER_BOSSSONIC_BOSSSONIC_H
#define GAME_PLAYER_BOSSSONIC_BOSSSONIC_H

#include "Game/Player/PlayerTargetBase.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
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

/* Create a Player::Npc::BossSonic::SubControlJump task (BossSonicSubControlJump.cpp) under
 * the character's controller, with a homing target or without one (names inferred). The task
 * stores itself in *slot while it runs when *slot is null, and clears it when it ends; slot may be
 * null. work must hold the character (m_npc must not have expired). The caller ignores the result
 * (void inferred). */
void CreateSubControlJump(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work,
                          const boost::weak_ptr<Target> &target);
void CreateSubControlJump(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work);
/* Creates a Player::Npc::BossSonic::SubControlDodge task (BossSonicSubControlDodge.cpp)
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
/* Creates Boss Sonic, registers it with NpcManager, starts its control Npc and gives its input the
 * pad of user 1. Returns its character info (name inferred). partner is the boss at whose side it
 * fights, Diablon. The allocation is unchecked, as in the Spawn functions of the other NPCs. */
boost::weak_ptr<CharInfo> Spawn(const boost::shared_ptr<CharInfo> &partner);
} // namespace BossSonic

/* Player::Npc::BossSonicTarget (class name from RTTI): the target object of Boss Sonic, 0x1C
 * bytes. Its vtable (USA 0x8055276C) overrides Update and GetNearestTarget (0x8029585C and
 * 0x80295834). Holds a 0x18-byte Pimpl object (Impl, name inferred). Defined in
 * BossSonicTarget.cpp. */
class BossSonicTarget : public PlayerTargetBase {
  public:
    struct Impl;

    /* The allocation of m_impl must succeed: the constructor passes it straight to Impl::Init
     * (USA 0x80295C68), which stores through it (USA 0x802959DC). */
    explicit BossSonicTarget(const boost::shared_ptr<Npc> &npc);
    virtual ~BossSonicTarget();

    virtual void Update();
    virtual boost::weak_ptr<Target> GetNearestTarget();

  private:
    /* Copying is disabled: owns a scoped_ptr. Declared and not defined. */
    BossSonicTarget(const BossSonicTarget &);
    BossSonicTarget &operator=(const BossSonicTarget &);

    /* Created by the constructor (USA 0x802959B8) and deleted by the destructor. */
    /* 0x18 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(BossSonicTarget, 0x1C);

} // namespace Npc
} // namespace Player

#endif
