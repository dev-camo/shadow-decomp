#ifndef GAME_PLAYERBEHAVIORLANDING_H
#define GAME_PLAYERBEHAVIORLANDING_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsGround (class name from RTTI at USA (GUPE8P) 0x804B0180, with
 * Player::Behavior::InitializeArgs as its only base): the arguments for Ground (id 1), 0xC bytes.
 * The constructor (USA 0x80084504) passes 1 to the base constructor and stores arg0 at 0x8; both
 * constructor and destructor (USA 0x800844A8) are defined in the class (inferred from their weak
 * emission right after GroundAttack::Update and vtable/RTTI placement in
 * PlayerBehaviorGroundAttack.cpp). */
class InitializeArgsGround : public InitializeArgs {
  public:
    InitializeArgsGround(bool arg0) : InitializeArgs(1), field_0x8(arg0) {}
    virtual ~InitializeArgsGround() {}

    /* 0x8 */ bool field_0x8;
};
CHECK_SIZEOF(InitializeArgsGround, 0xC);

/* Player::Behavior::Landing (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player landing behaviour with id 0x3 (0x24 bytes). Parameter and private member names are
 * inferred. */
class Landing : public Behavior {
  public:
    /* Leaves m_timer and m_landed uninitialized; Initialize() must run before Update(). */
    Landing(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Landing();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Landing: sets the status bits Gravity and UpFollowsGround, resets the ability
     * StickToGround, sets the abilities SpinDash and UseWeapon, plays motion 4 with blend 5.0f, and
     * initializes m_timer = 0.1f and m_landed = false (required before Update() reads them).
     * m_player and m_player->field_0x230 must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits Landing: clears the status bits Gravity and UpFollowsGround and resets the abilities
     * Jump, SpinDash, Attack and UseWeapon. m_player must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Requires Initialize() to have initialized m_timer and m_landed before the first call. Always
     * calls m_player->fn_80079720() and fn_8009728C(m_player, 0). When fn_800A9E1C(m_player)
     * returns true, requests behaviour 0 via fn_800A7F14(InitializeArgs(0)) and returns (the
     * executer can decline, leaving Landing active). Otherwise, when the status bit OnGround is
     * set: on the first grounded update (m_landed == false) sets m_landed = true and zeros
     * m_player->field_0x18 if the status bit HasInput is clear; decrements m_timer by dt, sets the
     * abilities Attack and Jump, and requests Ground via fn_800A7F14(InitializeArgsGround(false))
     * when (m_timer <= 0.0f && Vector3::LengthSquared(m_player->field_0x18) > 2500.0f) or the
     * status bit HasInput is set (the executer can decline, leaving Landing active). m_player and
     * m_player->field_0x22C (when a transition is requested) must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a Landing for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ float m_timer;
    /* 0x20 */ bool m_landed;
};
CHECK_SIZEOF(Landing, 0x24);

} // namespace Behavior
} // namespace Player

/* Landing's behaviour record (placeholder name, USA GUPE8P address 0x804B0858). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0858;

#endif
