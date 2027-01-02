#ifndef GAME_PLAYER_PLAYERBEHAVIORSPINDASH_H
#define GAME_PLAYER_PLAYERBEHAVIORSPINDASH_H

#include "Game/Player/PlayerBehavior.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

namespace Player {
namespace Behavior {

/* Player::Behavior::SpinDash (class name from RTTI): the player rolls up on the spot, charges while
 * the button is held, and then dashes off as a ball. 0x54 bytes in USA (GUPE8P); 0x58 bytes in
 * Japan (GUPJ8P) and PAL (GUPP8P). m_chargeTime and m_rollingRest have their names from the debug
 * display of the E3 2005 prototype (G9SJ8P, 0x800AA5A4), which labels them "ChargeTime" and
 * "RollingRest"; the other names are inferred. */
class SpinDash : public Behavior {
  public:
    enum Mode {
        MODE_CROUCH = 0, /* until the player's collision sphere is small */
        MODE_CHARGE,     /* until the button is released */
        MODE_DASH
    };

    SpinDash(const boost::shared_ptr<PlayerBase> &player);
    virtual ~SpinDash();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Stops the player, plays STATE_SPIN (blend 5.0f) and starts the sound (0xC) and the effect
     * (COMMON_EFFECT_SPINDASH) of the charge. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also gives the collision sphere its size back, and ends the attack, the sound and the
     * effect. */
    virtual void Finalize(Type::Id nextId);
    /* - EndActionCommand, which is sent when the button is released: ends the charge and its sound.
     * - StartJumpCommand and ChaosBlastCommand are refused if the player cannot stand up, the
     *   latter with sound 0. */
    virtual void OnCommand(CharCommand *command);
    /* Runs the mode and lets the effect follow the player. The player has the ability Jump only on
     * the ground.
     *
     * In MODE_DASH requests Fall when the player moves more along the ground's normal than along
     * the ground and can stand up; it then keeps at most s_maxAirSpeed along the normal. Outside
     * the USA it also requests Ground when the player has hardly moved for a tenth of a second in
     * spite of input and can stand upright. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* MODE_CROUCH: makes the collision sphere small. */
    void UpdateCrouch(float dt);
    /* MODE_CHARGE: lets the input turn the player. Requests Idle after 10 seconds. When the button
     * has been released, the player dashes forward with 150 to 1000 units a second and rolls for up
     * to 2 seconds; both depend on the time of the charge, of which at most one second counts. */
    void UpdateCharge(float dt);
    /* MODE_DASH: lets the input turn the player and its velocity, and keeps it from leaving the
     * ground. When m_rollingRest is over or the player has less than 150 units a second, it
     * requests Ground if the motion has ended and the player can stand up; otherwise the player
     * rolls on at that speed. */
    void UpdateDash(float dt);
    /* Starts the attack KIND_DASH and a belt (Effect::StartBelt), and sets the status bit
     * BehaviorAttack. */
    void StartAttack();
    void StopAttack();
    /* Brings the radius of the collision sphere one step closer to s_minRadius (lower), or to
     * m_savedRadius. Returns whether it has reached it. */
    bool StepRadius(bool lower);
    /* Returns whether the player has room above it for its full height. */
    bool CanStandUp();
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    /* The same against the direction of the gravity. Not in the USA versions. */
    bool CanStandUpright();
#endif

    /* 0x1C */ Mode m_mode;
    /* 0x20 */ float m_savedRadius; /* the radius of the collision sphere before the spin */
    /* 0x24 */ float m_chargeTime;
    /* 0x28 */ float m_rollingRest; /* seconds for which the player still rolls */
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    /* 0x2C */ float m_stuckTimer; /* seconds for which the player has hardly moved */
    /* 0x30 */ bool m_released;    /* the button has been released */
    /* 0x34 */ AudioLoopHandle m_sound;
    /* 0x50 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
#else
    /* 0x2C */ bool m_released; /* the button has been released */
    /* 0x30 */ AudioLoopHandle m_sound;
    /* 0x4C */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
#endif
};
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
CHECK_SIZEOF_GC(SpinDash, 0x58);
CHECK_SIZEOF_PS2(SpinDash, 0x80);
#else
CHECK_SIZEOF_GC(SpinDash, 0x54);
CHECK_SIZEOF_PS2(SpinDash, 0x70);
#endif

extern const BehaviorDesc g_spinDashBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
