#ifndef GAME_PLAYER_PLAYERBEHAVIORLAUNCH_H
#define GAME_PLAYER_PLAYERBEHAVIORLAUNCH_H

#include "Game/Player/PlayerBehavior.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsLaunch (class name from RTTI): the arguments for Launch, 0xC
 * bytes. The names of the member and the enumerators are inferred. */
class InitializeArgsLaunch : public InitializeArgs {
  public:
    /* The bits of m_flags. */
    enum Flag {
        FLAG_ATTACK = 0x1,       /* the player attacks, rolled up into the spinning ball */
        FLAG_AIM_WITH_BODY = 0x2 /* sets the status bit AimWithBody */
    };

    InitializeArgsLaunch(u32 flags) : InitializeArgs(Type::Launch), m_flags(flags) {}
    virtual ~InitializeArgsLaunch() {}

    /* 0x8 */ u32 m_flags;
};
CHECK_SIZEOF(InitializeArgsLaunch, 0xC);

/* Player::Behavior::Launch (class name from RTTI): the player flies where a gadget has launched it
 * (LaunchCommand), 0x2C bytes. The names of its members and enumerators are inferred. */
class Launch : public Behavior {
  public:
    /* The bit of m_flags. */
    enum Flag {
        FLAG_ATTACK = 0 /* InitializeArgsLaunch::FLAG_ATTACK was set */
    };

    Launch(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Launch();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Plays STATE_SPIN and starts the attack KIND_JUMP, or plays STATE_LAUNCH when the player does
     * not attack (both with blend 0.0f). In the second case the player of a user gets
     * COMMON_EFFECT_BLUR, except in a stage for two. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* After an attack the ability Attack stays set, and HomingAttack as well when Fall is next. */
    virtual void Finalize(Type::Id nextId);
    /* Empty. */
    virtual void OnCommand(CharCommand *command);
    /* Moves the player, which the input can steer. Requests Fall when the player no longer moves
     * within 45 degrees of the direction in which it was launched, and Landing on the ground. While
     * the touch flag LaunchContinue is set, it does neither and sets the status bit AimWithBody. An
     * attacking player turns to the input; otherwise it faces along its movement. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ BitSet32 m_flags;    /* Flag */
    /* 0x20 */ Vector3 m_launchDir; /* the direction in which the player was launched */
};
CHECK_SIZEOF_GC(Launch, 0x2C);
CHECK_SIZEOF_PS2(Launch, 0x30);

extern const BehaviorDesc g_launchBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
