#ifndef GAME_PLAYER_PLAYERBEHAVIORJUMP_H
#define GAME_PLAYER_PLAYERBEHAVIORJUMP_H

#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::Jump (class name from RTTI): the player jumps and rises until it starts to
 * fall, 0x44 bytes. m_mode and m_restTime have their names from the debug display of the E3 2005
 * prototype (G9SJ8P, 0x800A1C34), which labels them "Mode" and "RestTime"; the other names are
 * inferred. */
class Jump : public Behavior {
  public:
    enum Mode {
        MODE_START = 0,
        MODE_LIFT_OFF, /* until the motion ends; then the player rolls up */
        MODE_HOLD,     /* until the hold time is over, which ends MODE_LIFT_OFF as well */
        MODE_RISE,     /* until the player falls */
        MODE_FALL      /* requests Fall */
    };
    /* The bits of m_flags. */
    enum Flag {
        FLAG_SPIN = 0,      /* the player will roll up into the spinning ball (StartSpin) */
        FLAG_AIR_CONTROL,   /* the input moves and turns the player */
        FLAG_KEEP_FACING,   /* the player keeps facing m_facing */
        FLAG_FACE_MOVEMENT, /* the player faces in the direction in which it moves */
        FLAG_HOLD,          /* the jump button is held, which makes the jump higher */
        FLAG_NO_COLLISION   /* the player has no collision until it falls */
    };

    Jump(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Jump();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Starts the attack KIND_JUMP and one of these jumps:
     * - with input during ParallelMove a hop in the direction in which the player moves (200 units
     *   a second), while it keeps facing the same way,
     * - out of DarkSpin a jump without a motion of its own,
     * - out of Sliding a hop of the same speed as the first one,
     * - out of DriveVehicle a jump without collision until the player falls; it goes against the
     *   gravity when args has no direction,
     * - otherwise a jump that the input can steer and that gets higher while the button is held.
     *   When its direction points more across the player's up vector than along it, the player
     *   flies with the motion of JumpDash and faces along its movement.
     *
     * The player also takes along the velocity of what it stands on, unless that points against its
     * own. With an object in its hands it neither rolls up nor jumps higher for a held button. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also asks the effect of the spinning ball to stop. */
    virtual void Finalize(Type::Id nextId);
    /* EndJumpCommand, which is sent when the button is released, ends the hold time. */
    virtual void OnCommand(CharCommand *command);
    /* Requests Fall when the player falls, and Landing when it touches the ground after the first
     * ten frames. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Rolls the player up into the spinning ball: plays STATE_SPIN (blend 2.0f) and starts the
     * character's effect for it (EFFECT_SLOT_JUMP), unless it is still running. */
    void StartSpin();

    /* 0x1C */ int m_mode;         /* Mode */
    /* 0x20 */ Vector3 m_jumpDir;  /* the direction of the jump */
    /* 0x2C */ float m_restTime;   /* seconds for which the button can still make the jump higher */
    /* 0x30 */ BitSet32 m_flags;   /* Flag */
    /* 0x34 */ Vector3 m_facing;   /* see FLAG_KEEP_FACING */
    /* 0x40 */ int m_noLandFrames; /* frames until the ground counts */
};
CHECK_SIZEOF_GC(Jump, 0x44);
CHECK_SIZEOF_PS2(Jump, 0x60);

extern const BehaviorDesc g_jumpBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
