#ifndef GAME_PLAYER_PLAYERBEHAVIORAIRATTACK_H
#define GAME_PLAYER_PLAYERBEHAVIORAIRATTACK_H

#include "Game/Player/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::AirAttack (class name from RTTI): the player attacks in the air, with its
 * weapon or without one, and does not fall while it does so, 0x28 bytes. m_mode has its name from
 * the debug display of the E3 2005 prototype (G9SJ8P, 0x8009596C), which labels it "Mode"; the
 * other names are inferred. */
class AirAttack : public Behavior {
  public:
    /* The two START modes last one frame, in which the weapon begins. */
    enum Mode {
        MODE_STRIKE = 0, /* a blow, with a stick or without a weapon, until the motion ends */
        MODE_SHOOT = 2,  /* gun, cannon or laser, until 0.3 seconds after the last shot */
        MODE_LOCKON_START,
        MODE_LOCKON, /* lock-on weapon, until it has stopped */
        MODE_FINISH, /* 0.125 seconds after the weapon has stopped */
        MODE_VACUUM_START,
        MODE_VACUUM /* vacuum weapon, until it has stopped */
    };

    explicit AirAttack(const boost::shared_ptr<PlayerBase> &player);
    virtual ~AirAttack();
    /* False during another AirAttack. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Chooses the motion and the mode by the type of the weapon. Starts the weapon
     * (Player::WeaponBase::StartUse), unless it is a stick, and the air jet
     * (Effect::StartAirJet). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Marks the commands of the attack button (StartAttackCommand and EndAttackCommand) as
     * received, so that they have no effect. */
    virtual void OnCommand(CharCommand *command);
    /* Requests Fall when the attack is over or the player has lost the weapon. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Turns the player while it shoots: in the direction of the camera during ParallelMove, else in
     * the direction of the movement (TurnToMoveDirection). */
    void UpdateRotation(float dt);

    /* 0x1C */ Mode m_mode;
    /* 0x20 */ float m_timer;    /* seconds until MODE_SHOOT or MODE_FINISH ends */
    /* 0x24 */ bool m_hasWeapon; /* the player attacks with a weapon */
};
CHECK_SIZEOF(AirAttack, 0x28);

extern const BehaviorDesc g_airAttackBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
