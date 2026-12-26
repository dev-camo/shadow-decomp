#ifndef GAME_PLAYERBEHAVIORSOMETHINGHANG_H
#define GAME_PLAYERBEHAVIORSOMETHINGHANG_H

#include "Game/PlayerBehavior.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsSomethingHang (class name from RTTI): the arguments for
 * SomethingHang, 0x1C bytes. TouchHangCommand builds them from its own members. The names of the
 * members are inferred. */
class InitializeArgsSomethingHang : public InitializeArgs {
  public:
    InitializeArgsSomethingHang(const boost::weak_ptr<CharInfo> &target, const Vector3 *position,
                                const UnkRotation3 *angles, u32 flags)
        : InitializeArgs(Type::SomethingHang), m_target(target), m_position(position),
          m_angles(angles), m_flags(flags) {}
    virtual ~InitializeArgsSomethingHang() {}

    /* 0x08 */ boost::weak_ptr<CharInfo> m_target;
    /* 0x10 */ const Vector3 *m_position;
    /* 0x14 */ const UnkRotation3 *m_angles;
    /* 0x18 */ u32 m_flags; /* TouchHangCommand::HangFlag */
};
CHECK_SIZEOF(InitializeArgsSomethingHang, 0x1C);

/* Player::Behavior::SomethingHang (class name from RTTI): the player hangs on an object that
 * carries it, for example a coaster or a rocket, 0x34 bytes. The names of its functions and members
 * are inferred. */
class SomethingHang : public Behavior {
  public:
    SomethingHang(const boost::shared_ptr<PlayerBase> &player);
    virtual ~SomethingHang();
    /* False for a short time after the player has let go (m_hangWaitTime) and while it holds an
     * object. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsSomethingHang. Stops the player, plays STATE_HANG (blend 2.0f) and sends
     * the object a RideCommand. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also sends the object a LeaveCommand, and before it a CancelCommand when the player is hurt
     * (Damage) or dies (Dead). */
    virtual void Finalize(Type::Id nextId);
    /* - AccelerateInputCommand (1): passes the input on to the object.
     * - StartActionCommand (0x106): requests Fall, unless HANG_NO_LET_GO is set.
     * - TouchHangCommand (0x112): takes over its object, place and flags. */
    virtual void OnCommand(CharCommand *command);
    /* Requests Fall when the object no longer exists. Otherwise the player moves along with it, and
     * the object receives a UseCommand once the player is at its place. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Returns the way from the player's position to its hands, turned by *m_angles. */
    Vector3 GetHangOffset() const;
    /* Moves the player so that its hands are at *m_position, smoothly for the first 0.1 seconds,
     * and gives it the rotation *m_angles. */
    void MoveToHangPosition(float dt);

    /* 0x1C */ boost::weak_ptr<CharInfo> m_target; /* the object */
    /* 0x24 */ const Vector3 *m_position;          /* of the hands; belongs to the object */
    /* 0x28 */ const UnkRotation3 *m_angles;       /* of the player; belongs to the object */
    /* 0x2C */ float m_blendTimer;                 /* seconds until the player is at its place */
    /* 0x30 */ u32 m_flags;                        /* TouchHangCommand::HangFlag */
};
CHECK_SIZEOF(SomethingHang, 0x34);

extern const BehaviorDesc g_somethingHangBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
