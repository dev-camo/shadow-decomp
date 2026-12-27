#ifndef GAME_PLAYERBEHAVIORGROUND_H
#define GAME_PLAYERBEHAVIORGROUND_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerPath.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct Vector3;

namespace Player {
namespace Behavior {

/* Player::Behavior::Ground (class name from RTTI): the player walks, runs and brakes on the ground,
 * 0x40 bytes. m_mode, m_accelRatio, m_rotateRatio and m_inputDifference have their names from the
 * debug display of the E3 2005 prototype (G9SJ8P, 0x8009DCE0), which labels them "Mode",
 * "AccelRatio", "RotateRatio" and "InputDifference"; the other names are inferred. */
class Ground : public Behavior {
  public:
    enum Mode {
        MODE_RUN = 0,
        MODE_PARALLEL_MOVE, /* while the status bit ParallelMove is set */
        MODE_BRAKE,
        MODE_BRAKE_2 /* never requested; plays PlayerMotion::STATE_BRAKE_2 */
    };

    Ground(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Ground();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsGround. Plays STATE_RUN (blend 15.0f) and lets the head turn to the
     * target (SetLookAtTarget). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Handles three commands, and these only in MODE_RUN:
     * - SetLoopPathCommand (0x10C): the player follows the path, if it touches the loop (touch flag
     *   Loop) and has the ability StickToGround.
     * - StartParallelMoveCommand (0x124): plays STATE_PARALLEL_MOVE (blend 15.0f).
     * - EndParallelMoveCommand (0x125): plays STATE_RUN (blend 15.0f). */
    virtual void OnCommand(CharCommand *command);
    /* Runs the mode. Around it:
     * - A weapon that has fired slows the player down (WeaponBase::GetShootBrake).
     * - The player has the ability StickToGround above 250 units a second, the status bit HighSpeed
     *   above 150, except with ParallelMove, and the ability Sliding above s_slidingMinSpeed.
     * - Requests Ottotto at the edge of a cliff (FindCliffEdge) and Fall anywhere else in the air.
     *   Without StickToGround the player is also pushed off ground steeper than 65 degrees and
     *   falls. Requests Idle below s_stopSpeed. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* MODE_RUN: moves and turns the player by the input, or along the path of a loop.
     * - m_accelRatio grows while the input points to the player's front, up to a limit that depends
     *   on the angle between them. A weak input lets it fall, and without input it follows the
     *   speed.
     * - With the status bit HighSpeed a full input accelerates the player in the direction in which
     *   it faces.
     * - The player turns more slowly the faster it is.
     * - The motion's parameter follows the speed, from 0 to 4. From 100 units a second on the
     *   status bit FastRun is set, and Shadow and the two-player characters have the run jet,
     *   unless they hold an object. */
    void UpdateRun(float dt);
    /* MODE_PARALLEL_MOVE: moves the player by the input, at most with s_parallelMoveMaxSpeed, while
     * it faces in the camera's direction. Requests Idle when it stands still without input. */
    void UpdateParallelMove(float dt);
    /* MODE_BRAKE: plays STATE_BRAKE and sound 7, and goes back to MODE_RUN at the end of the
     * motion. The status bit Brake is set meanwhile. */
    void UpdateBrake(float dt);
    /* The mode that follows on MODE_RUN: MODE_BRAKE when the input points backwards and the player
     * has 200 units a second or more. On the path of a loop, with the status bit IgnoreAccel and
     * without input it stays MODE_RUN. */
    int GetNextMode(const Vector3 &inputDirection);
    /* The status bit IgnoreSearchPath is set as long as the player follows the path. */
    void EnterLoopPath(const Path &path);
    void LeaveLoopPath();
    /* Sets m_accelMin and m_accelMax: 1000 and 3000 with an object in the hands, otherwise 1000 and
     * 15000 times the character's accelScale. */
    void UpdateAccelLimits();
    /* Sets m_accelRatio by the speed: m_accelMin below 30 units a second, m_accelMax from 750
     * on. */
    void SetAccelFromSpeed();

    /* 0x1C */ int m_mode;       /* Mode */
    /* 0x20 */ int m_step;       /* 0 in the first frame of a mode, then 1 */
    /* 0x24 */ float m_accelMin; /* the limits of m_accelRatio */
    /* 0x28 */ float m_accelMax;
    /* 0x2C */ float m_accelRatio;
    /* 0x30 */ float m_rotateRatio;
    /* The angle between the input and the player's front in radians, or 360 while there is little
     * input. The prototype's debug display prints it in degrees; nothing in this file reads it. */
    /* 0x34 */ float m_inputDifference;
    /* 0x38 */ Path m_loopPath;
};
CHECK_SIZEOF(Ground, 0x40);

extern const BehaviorDesc g_groundBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
