#ifndef GAME_PLAYERBEHAVIORCHAOSBLAST_H
#define GAME_PLAYERBEHAVIORCHAOSBLAST_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::ChaosBlast (class name from RTTI): the player's Chaos Blast, 0x2C bytes. The
 * names of its functions, members and enumerators are inferred. */
class ChaosBlast : public Behavior {
  public:
    enum Mode {
        MODE_START = 0,
        MODE_CHARGE, /* until FLAG_CHARGED is set */
        MODE_BLAST,
        MODE_END /* after the end of the motion */
    };
    enum Flag { FLAG_CHARGED = 0 /* the motion event 0x5000 has come */ };

    ChaosBlast(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ChaosBlast();
    /* False while the status bit NoChaosPower is set. The player's sound 0x1B plays then. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Stops the player and plays STATE_CHAOS_BLAST (blend 0.0f), the jingle 0 and the camera work
     * CAMERA_DEMO_CHAOS_BLAST. Until Finalize the player is invincible, and its own camera never
     * makes it transparent (SetIgnoreCameraTranparent). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Only calls IgnoreCommandDuringChaosPower. */
    virtual void OnCommand(CharCommand *command);
    /* Runs the mode:
     * - MODE_START launches the effect 0x25.
     * - MODE_CHARGE accelerates the player upwards. When FLAG_CHARGED is set, it launches the
     *   effect 0x45, starts the attack KIND_CHAOS_BLAST, shakes the camera and takes 10000 from the
     *   dark gauge.
     * - MODE_BLAST lets the attack's radius grow for 1.5 seconds.
     * - MODE_END requests Fall. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* The player's m_motionEventHandler: the motion event 0x5000 sets FLAG_CHARGED. */
    void OnMotionEvent(MotionEventArgs &event);

    /* 0x1C */ int m_mode;                   /* Mode */
    /* 0x20 */ UnkBitFlags_80014E04 m_flags; /* Flag */
    /* 0x24 */ float m_radius;               /* of the attack */
    /* 0x28 */ float m_timer;                /* seconds of MODE_BLAST, at most 1.5 */
};
CHECK_SIZEOF(ChaosBlast, 0x2C);

extern const BehaviorDesc g_chaosBlastBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
