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

/* Player::Behavior::ChaosBlast (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the Chaos Blast behaviour (0x2C bytes). Parameter, helper and private member names are
 * inferred. */
class ChaosBlast : public Behavior {
  public:
    /* Leaves m_state, m_radius and m_timer uninitialized; Initialize() must run before
     * Update(). */
    ChaosBlast(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ChaosBlast();
    /* Returns true when the status bit NoChaosPower is clear; otherwise plays sound 0x1B on
     * m_player->m_sound and returns false. m_player and m_sound must be non-null (unchecked). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters ChaosBlast: resets the status bit OnGround, sets the status bit ChaosBlast, calls
     * m_player->SetInvincible(true), plays STATE_CHAOS_BLAST (blend 0.0f), installs fn_8007ACA8
     * bound to a raw this pointer as m_player->m_motionEventHandler (Finalize() must clear it
     * before ChaosBlast is destroyed), starts the camera work CAMERA_DEMO_CHAOS_BLAST
     * (Effect::StartCameraDemo), zeros m_player->field_0x18 via Vector3::Clear, sets m_state = 0,
     * clears m_flags, calls fn_801D3888(0), calls fn_8034DE74(7, m_player->field_0x54, 3.0f), and
     * calls m_player->SetIgnoreCameraTranparent(m_player->field_0x54, true). m_player and
     * referenced sub-tasks must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits ChaosBlast: resets the status bits ChaosBlast and BehaviorAttack, calls
     * m_player->SetInvincible(false), ends the attack, clears m_player->m_motionEventHandler, stops
     * the shake of camera unit 0, calls fn_801D3838(0), and calls
     * m_player->SetIgnoreCameraTranparent(m_player->field_0x54, false). m_player and referenced
     * sub-tasks must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Forwards command to fn_8007C810. command must be non-null (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Advances ChaosBlast through states 0-3:
     * - 0: creates effect 0x25 and sets m_state = 1.
     * - 1: while m_flags bit 0 is clear, adds m_player->GetUp() * 12.5f to field_0x24. Once it is
     *   set, zeros field_0x18, creates effect 0x45, sets the status bit BehaviorAttack, starts the
     *   attack KIND_CHAOS_BLAST, sets m_radius to 10 units and m_timer = 0.0f, shakes camera unit 0
     *   without a time limit (amplitude 2.0f, frequency 15.0f), takes 10000 off the dark gauge, and
     *   sets m_state = 2.
     * - 2: advances m_timer (clamped to 1.5f), interpolates m_radius from 10 to 200 units by
     *   pow(m_timer / 1.5f, 0.75f), and passes m_radius to Attack::SetRadius.
     * - 3: requests Fall via m_player->m_executer->ChangeBehavior and returns without stepping
     *   movement/collision.
     *
     * In the other states it then runs PlayerBase::UpdatePosition and MoveWithCollision(m_player,
     * 0), and sets m_state = 3 when IsMotionEnd(m_player) succeeds. m_player and referenced
     * sub-tasks must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a ChaosBlast for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Motion event callback bound to m_player->m_motionEventHandler: sets m_flags bit 0 when
     * event.eventId == 0x5000. */
    void fn_8007ACA8(MotionEventArgs &event);

    /* 0x1C */ int m_state;
    /* 0x20 */ UnkBitFlags_80014E04 m_flags;
    /* 0x24 */ float m_radius;
    /* 0x28 */ float m_timer;
};
CHECK_SIZEOF(ChaosBlast, 0x2C);

extern const BehaviorDesc g_chaosBlastBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
