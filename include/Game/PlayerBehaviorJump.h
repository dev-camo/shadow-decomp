#ifndef GAME_PLAYERBEHAVIORJUMP_H
#define GAME_PLAYERBEHAVIORJUMP_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::Jump (class name from RTTI, with Player::Behavior::Behavior as its base): the
 * Jump behaviour (0x44 bytes). m_mode and m_restTime have their names from the debug display of the
 * E3 2005 prototype (G9SJ8P, 0x800A1C34), which labels them "Mode" and "RestTime"; the other names
 * are inferred. */
class Jump : public Behavior {
  public:
    /* Leaves m_mode, m_jumpDir, m_restTime, m_facing and m_noLandFrames uninitialized;
     * Initialize() must run before Update(). */
    Jump(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Jump();
    /* Always returns true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters Jump from args (dynamically cast to InitializeArgsJump, unchecked non-null). Sets
     * jump direction, velocity, motion and attack state according to previousId and player flags.
     * m_player and referenced sub-tasks must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits Jump: clears jump/air/attack flags, ends the attack, and marks the jump-ball effect
     * (EFFECT_SLOT_JUMP of the motion control's m_effects) for removal when still alive. m_player
     * and referenced sub-tasks must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Handles command 0x105 by clearing m_flags bit 4, zeroing m_restTime, and marking the command
     * as received. command must be non-null (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Advances Jump through states 0-4, applying hold boost, gravity/steering, motion transitions,
     * and landing/fall transitions. m_player and referenced sub-tasks must be non-null
     * (unchecked). */
    virtual void Update(float dt);
    /* Empty override of Behavior::PrintDebug. */
    virtual void PrintDebug();

    /* Allocates a Jump for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Plays STATE_SPIN (blend 2.0f) and spawns the character's jump-ball effect into
     * EFFECT_SLOT_JUMP of the motion control's m_effects when that weak pointer has expired. */
    void fn_80087128();

    /* 0x1C */ int m_mode;
    /* 0x20 */ Vector3 m_jumpDir;
    /* 0x2C */ float m_restTime;
    /* 0x30 */ UnkBitFlags_80014E04 m_flags;
    /* 0x34 */ Vector3 m_facing;
    /* 0x40 */ int m_noLandFrames;
};
CHECK_SIZEOF(Jump, 0x44);

extern const BehaviorDesc g_jumpBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
