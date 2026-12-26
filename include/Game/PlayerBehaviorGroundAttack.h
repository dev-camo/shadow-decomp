#ifndef GAME_PLAYERBEHAVIORGROUNDATTACK_H
#define GAME_PLAYERBEHAVIORGROUNDATTACK_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::GroundAttack (class name from RTTI): the player strikes up to three blows on
 * the ground, with a stick or without a weapon, 0x24 bytes. The debug display of the E3 2005
 * prototype (G9SJ8P, 0x8009F498) labels m_combination "Combination" and the bits 2 and 3 of m_flags
 * "NextAttack" and "SpinDash"; the other names are inferred. */
class GroundAttack : public Behavior {
  public:
    /* The bits of m_flags. */
    enum Flag {
        FLAG_LAND = 0,    /* the motion has reached the landing */
        FLAG_BLOW_ENDED,  /* the motion has reached the end of a blow */
        FLAG_NEXT_ATTACK, /* another blow is wanted */
        FLAG_SPIN_DASH,   /* never set; the first blow would end with SpinDash */
        FLAG_WITH_WEAPON
    };

    GroundAttack(const boost::shared_ptr<PlayerBase> &player);
    virtual ~GroundAttack();
    /* False with a weapon other than a stick. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Plays STATE_GROUND_ATTACK, with a stick STATE_GROUND_ATTACK_STICK (blend 0.0f). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also adds the motion's own movement (m_rootMove, for 60 frames a second) to the velocity. */
    virtual void Finalize(Type::Id nextId);
    /* StartAttackCommand (0x102) asks for another blow, unless the player holds an object.
     * EndAttackCommand (0x103) resets FLAG_SPIN_DASH. */
    virtual void OnCommand(CharCommand *command);
    /* Lets the input move and turn the player during the first two blows. When one of them is over,
     * the next one follows if it is wanted; if not, requests Ground. The third one is made in the
     * air when the player has no weapon. FLAG_LAND requests Landing. Also requests Idle at the end
     * of the motion and when the player loses its weapon, and Fall in the air. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* The player's m_motionEventHandler: the motion event 0x5000 sets FLAG_BLOW_ENDED with the
     * value 1 and FLAG_LAND with the value 5. */
    void OnMotionEvent(MotionEventArgs &event);

    /* 0x1C */ int m_combination;            /* the number of the blow, from 1 on */
    /* 0x20 */ UnkBitFlags_80014E04 m_flags; /* Flag */
};
CHECK_SIZEOF(GroundAttack, 0x24);

extern const BehaviorDesc g_groundAttackBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
