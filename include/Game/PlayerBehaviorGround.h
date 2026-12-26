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

/* Player::Behavior::Ground (class name from RTTI, with Player::Behavior::Behavior as its base): the
 * Ground behaviour (0x40 bytes). m_mode, m_accelRatio, m_rotateRatio and m_inputDifference have
 * their names from the debug display of the E3 2005 prototype (G9SJ8P, 0x8009DCE0), which labels
 * them "Mode", "AccelRatio", "RotateRatio" and "InputDifference"; the other names are inferred. */
class Ground : public Behavior {
  public:
    /* Initializes m_accelMin/m_accelMax via fn_80082CC8(), sets m_accelRatio = m_accelMin and
     * m_rotateRatio = 2.0f. Leaves m_mode, m_subState and m_inputDifference uninitialized;
     * Initialize() must run before Update(). */
    Ground(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Ground();
    /* Returns true unconditionally. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters Ground from args (static_cast to InitializeArgsGround): refreshes acceleration bounds
     * via fn_80082CC8(), sets m_accelRatio to m_accelMax when args.m_startsAtMaxAccel is set or
     * calls fn_80082C48() otherwise, resets m_mode/m_subState, updates flags, lets the head turn to
     * the target (SetLookAtTarget), plays STATE_RUN (blend 15.0f), and clears m_loopPath. m_player
     * and m_player->m_motion must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits Ground: clears flags, stops the turning of the head when there is a motion, releases
     * m_loopPath via fn_80082D4C(), and stops the run jet (Effect::StopRunJet). m_player and
     * m_player->m_effect must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Handles CharCommands while m_mode == 0: SetLoopPathCommand (0x10C, marks the command as
     * received and starts loop path via fn_80082D9C when player flags permit) and motion switches
     * 0x124 / 0x125. command, m_player, and m_player->m_motion must be non-null (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Advances Ground movement (with weapon weight scaling when carrying a weapon), dispatches
     * state updates, updates speed flags, and transitions to Ottotto, Fall, or Idle. m_player and
     * referenced sub-tasks must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a Ground for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    void fn_800831D8(float dt);
    void fn_80082FF4(float dt);
    void fn_80082F04(float dt);
    int fn_80082DF0(const Vector3 &inputDir);
    void fn_80082D9C(const Path &path);
    void fn_80082D4C();
    void fn_80082CC8();
    void fn_80082C48();

    /* 0x1C */ int m_mode;
    /* 0x20 */ int m_subState;
    /* 0x24 */ float m_accelMin;
    /* 0x28 */ float m_accelMax;
    /* 0x2C */ float m_accelRatio;
    /* 0x30 */ float m_rotateRatio;
    /* The angle between the input and the player's front in radians, or 360 while there is little
     * input; nothing in this file reads it. The debug display of the E3 2005 prototype (G9SJ8P,
     * 0x8009DCE0) prints it in degrees as "InputDifference" (name inferred from this label). */
    /* 0x34 */ float m_inputDifference;
    /* 0x38 */ Path m_loopPath;
};
CHECK_SIZEOF(Ground, 0x40);

extern const BehaviorDesc g_groundBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
