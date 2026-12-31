#ifndef GAME_PLAYER_PLAYERBEHAVIORCHAOSCONTROL_H
#define GAME_PLAYER_PLAYERBEHAVIORCHAOSCONTROL_H

#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerMotionEventArgs.h"
#include "Game/System/BitSet.h"
#include "Game/Player/PlayerPath.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Marks some commands as received, so that they have no effect during a Chaos power. They would
 * move the player or change its behaviour or its motion. ChaosBlast calls it too (name
 * inferred). */
void IgnoreCommandDuringChaosPower(CharCommand *command);

/* Player::Behavior::ChaosControl (class name from RTTI): the player's Chaos Control, 0x3C bytes.
 * The player flies through the stage along a path (Path::KIND_CHAOS_CONTROL). In a stage with
 * chaosControlSlowsTime it starts the slow motion instead. m_mode, m_flags and m_time have their
 * names from the debug display of the E3 2005 prototype (G9SJ8P, 0x800969F0), which labels them
 * "Mode", "flag" and "time"; the other names are inferred. */
class ChaosControl : public Behavior {
  public:
    enum Mode {
        MODE_START = 0,
        MODE_CHARGE, /* until FLAG_CHARGED is set */
        MODE_MOVE,   /* along the path */
        MODE_END,
        MODE_SLOW_TIME /* the only mode with FLAG_SLOW_TIME; until FLAG_CHARGED is set */
    };
    enum Flag {
        FLAG_NO_CANCEL = 0, /* the player has touched ChaosControlCancelOff, see PlayerTouch */
        FLAG_CANCEL,        /* the player wants to stop, or the hero gauge is empty */
        FLAG_CHARGED,       /* MOTION_EVENT_ATTRIBUTE has come */
        FLAG_SLOW_TIME      /* there is no path; Finalize starts the slow motion */
    };

    ChaosControl(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ChaosControl();
    /* False after ChaosControl itself and while the status bit Slow is set. In a stage with
     * chaosControlSlowsTime sets FLAG_SLOW_TIME. Elsewhere there has to be a path
     * (Path::SearchChaosControlPath) that the player can start on (CanStartChaosControl). Without
     * one, and while the status bit NoChaosPower is set, plays the player's sound 0x1B and returns
     * false. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Stops the player and plays STATE_CHAOS_CONTROL (blend 0.0f), PLAYER_JINGLE_CHAOS_CONTROL, or
     * PLAYER_JINGLE_CHAOS_CONTROL_SLOW with FLAG_SLOW_TIME, and the camera work
     * CAMERA_DEMO_CHAOS_CONTROL. Until Finalize the player is invincible, and its own camera never
     * makes it transparent (SetIgnoreCameraTranparent). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Calls IgnoreCommandDuringChaosPower. StartActionCommand sets FLAG_CANCEL. */
    virtual void OnCommand(CharCommand *command);
    /* Requests Fall when there is neither FLAG_SLOW_TIME nor a path for Chaos Control. Runs the
     * mode:
     * - MODE_CHARGE: when FLAG_CHARGED is set, starts the attack KIND_CHAOS_CONTROL, the effect and
     *   the vibration.
     * - MODE_MOVE brings m_speed closer to s_maxSpeed and moves the player along the path. This
     *   empties a full hero gauge in about 4.5 seconds.
     * - MODE_END plays the sound 0x1C and requests Fall.
     * - MODE_SLOW_TIME accelerates the player upwards and requests Fall when FLAG_CHARGED is set.
     *
     * The flight ends at the end of the path, where the player touches ChaosControlStop, and with
     * FLAG_CANCEL. This flag does not count during the first two seconds of the flight and while
     * FLAG_NO_CANCEL is set. */
    virtual void Update(float dt);
    /* Empty. */
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* The player's m_motionEventHandler: MOTION_EVENT_ATTRIBUTE sets FLAG_CHARGED. */
    void OnMotionEvent(MotionEventArgs &event);
    /* Takes the player's position and rotation from its place on the path. */
    void UpdateTransform(float dt);

    /* 0x1C */ Mode m_mode;
    /* 0x20 */ BitSet32 m_flags; /* Flag */
    /* 0x24 */ Path m_path;
    /* 0x2C */ float m_speed; /* units a second */
    /* 0x30 */ float m_time;  /* seconds of the flight */
    /* 0x34 */ boost::weak_ptr<Vibration::RequestHandle> m_vibration;
};
CHECK_SIZEOF(ChaosControl, 0x3C);

extern const BehaviorDesc g_chaosControlBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
