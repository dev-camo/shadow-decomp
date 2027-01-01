#ifndef GAME_PLAYER_PLAYERBEHAVIORWALLHANG_H
#define GAME_PLAYER_PLAYERBEHAVIORWALLHANG_H

#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerMotionEventArgs.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;
class CharInfo;

namespace Player {
namespace Behavior {

/* The collision attributes for hanging on a wall (names inferred). The player hangs only on walls
 * that have the first (2) and, coming from JumpDash or WallJump, not the second (0x200). During the
 * run along a wall, walls with the first also count as ground. */
extern u32 g_wallHangAttribute;
extern u32 g_noWallHangAttribute;

/* Player::Behavior::InitializeArgsWallHang (class name from RTTI): the arguments for WallHang, 0x1C
 * bytes. JumpDash and WallJump build them when the player hits a wall. The names of the members are
 * inferred. */
class InitializeArgsWallHang : public InitializeArgs {
  public:
    InitializeArgsWallHang(const Vector3 &wallNormal, const boost::weak_ptr<CharInfo> &charInfo)
        : InitializeArgs(Type::WallHang), m_wallNormal(wallNormal), m_charInfo(charInfo) {}

    /* 0x08 */ Vector3 m_wallNormal;
    /* 0x14 */ boost::weak_ptr<CharInfo> m_charInfo; /* to which the wall belongs; may be empty */
};
CHECK_SIZEOF_GC(InitializeArgsWallHang, 0x1C);
CHECK_OFFSETOF_GC(InitializeArgsWallHang, m_wallNormal, 0x8);
CHECK_OFFSETOF_GC(InitializeArgsWallHang, m_charInfo, 0x14);

/* Player::Behavior::WallHang (class name from RTTI): the player holds on to a wall at its side,
 * runs along it or jumps off, 0x50 bytes. m_mode, m_restTime and m_hangSide have their names from
 * the debug display of the E3 2005 prototype (G9SJ8P, 0x800AD15C), which labels them "Mode",
 * "RestTime" and "Hang"; the other names are inferred. */
class WallHang : public Behavior {
  public:
    enum Mode {
        MODE_HANG = 0,
        MODE_START_RUN, /* for one update */
        MODE_RUN
    };
    /* The side of the player at which the wall is. */
    enum Side { SIDE_RIGHT = 0, SIDE_LEFT };

    explicit WallHang(const boost::shared_ptr<PlayerBase> &player);
    virtual ~WallHang();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsWallHang. Stops the player and turns it along the wall. While it is at
     * the wall, it moves along with the character to which the wall belongs. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Both commands do nothing until m_lockTimer is over:
     * - StartJumpCommand: sends the wall's character a WallJumpCommand and requests WallJump in the
     *   direction of GetJumpDirection.
     * - StartActionCommand: lets go. */
    virtual void OnCommand(CharCommand *command);
    /* In MODE_HANG the player plays STATE_WALL_HANG_RIGHT or STATE_WALL_HANG_LEFT, and input
     * forward starts the run. In MODE_RUN the wall counts as the ground (status bit WallRun), and
     * the player accelerates forward for at most one second.
     *
     * The player lets go when m_restTime is over, when the ground is less than 10 units below it,
     * in MODE_HANG when the wall is no longer beside it, and in MODE_RUN when it does not touch the
     * wall any more or there is no input forward. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Returns the direction in which the player jumps off: the input, if it points away from the
     * wall within 45 degrees, otherwise the wall's normal turned by 45 degrees forward or back, as
     * the input points. Without input it is the wall's normal. */
    Vector3 GetJumpDirection();
    /* Turns the player along the wall with this normal, in the direction that is closest to the one
     * in which it looks, and finds out at which side the wall is. */
    void AlignToWall(const Vector3 &normal);
    /* The callback for the player's collisions during the run: follows the wall's normal and counts
     * the contacts with walls that have the attribute g_wallHangAttribute. */
    void OnCollision(CollisionEventArgs &event);
    /* Returns whether the wall is still beside the player. */
    bool IsWallBeside();
    /* Moves the player away from the wall with 50 units a second and requests Fall. */
    void LetGo();

    /* 0x1C */ Mode m_mode;
    /* 0x20 */ Vector3 m_wallNormal;
    /* 0x2C */ Vector3 m_inputDir;
    /* 0x38 */ float m_lockTimer;  /* seconds until input and commands count */
    /* 0x3C */ float m_restTime;   /* seconds until the player lets go */
    /* 0x40 */ int m_wallHitCount; /* contacts with the wall in the last update of the run */
    /* 0x44 */ Side m_hangSide;
    /* 0x48 */ boost::weak_ptr<CharInfo> m_wallInfo; /* to which the wall belongs */
};
CHECK_SIZEOF_GC(WallHang, 0x50);
CHECK_SIZEOF_PS2(WallHang, 0x60);

extern const BehaviorDesc g_wallHangBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
