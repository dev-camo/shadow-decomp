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

/* Player::Behavior::ChaosBlast (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the Chaos Blast behaviour with id 0x1C (0x2C bytes). Parameter, helper and private member
 * names are inferred. */
class ChaosBlast : public Behavior {
  public:
    /* Leaves m_state, m_radius and m_timer uninitialized; Initialize() must run before
     * Update(). */
    ChaosBlast(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ChaosBlast();
    /* Returns true when the status bit NoChaosPower is clear; otherwise plays sound 0x1B on
     * m_player->m_sound and returns false. m_player and m_sound must be non-null (unchecked). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters ChaosBlast: resets the status bit OnGround, sets the status bit ChaosBlast, calls
     * m_player->SetInvincible(true), plays motion 0x24 (blend 0.0f), installs fn_8007ACA8 bound to
     * a raw this pointer as m_player->m_motionEventHandler (fn_802EB454() must clear it before
     * ChaosBlast is destroyed), calls fn_800A2D7C(m_player->m_effect, 0), zeros
     * m_player->field_0x18 via Vector3::Clear, sets m_state = 0, clears m_flags, calls
     * fn_801D3888(0), calls fn_8034DE74(7, m_player->field_0x54, 3.0f), and calls
     * m_player->SetIgnoreCameraTranparent(m_player->field_0x54, true). m_player and referenced
     * sub-tasks must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits ChaosBlast: resets the status bits ChaosBlast and BehaviorAttack, calls
     * m_player->SetInvincible(false), stops the attack via fn_8007792C, clears
     * m_player->m_motionEventHandler, stops the shake of camera unit 0, calls fn_801D3838(0), and
     * calls m_player->SetIgnoreCameraTranparent(m_player->field_0x54, false). m_player and
     * referenced sub-tasks must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Forwards command to fn_8007C810. command must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Advances ChaosBlast through states 0-3:
     *   0: spawns effect 0x25 via fn_800A27D4 and sets m_state = 1.
     *   1: while m_flags bit 0 is clear, adds m_player->GetUp() * 12.5f to field_0x24; once
     *   set, zeros field_0x18, spawns effect 0x45, sets the status bit BehaviorAttack, starts
     *   attack 0xA, sets m_radius to 10 units and m_timer = 0.0f, shakes camera unit 0 without a
     *   time limit (amplitude 2.0f, frequency 15.0f), takes 10000 off the dark gauge, and sets
     *   m_state = 2.
     *   2: advances m_timer (clamped to 1.5f), interpolates m_radius from 10 to 200 units by
     *   pow(m_timer / 1.5f, 0.75f), and passes m_radius to fn_80077908(m_player->m_attack).
     *   3: requests behaviour 2 via m_player->m_executer->fn_800A7F14 and returns without stepping
     *   movement/collision. For states other than 3, runs PlayerBase::UpdatePosition,
     *   fn_8009728C(m_player, 0), and sets m_state = 3 when fn_800A9E1C(m_player) succeeds.
     *   m_player and referenced sub-tasks must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a ChaosBlast for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    /* Empty callback stored in the second slot of ChaosBlast's behaviour record (lbl_804AF894). */
    static void fn_8007AC5C(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Motion event callback bound to m_player->m_motionEventHandler: sets m_flags bit 0 when
     * event.field_0x0 == 0x5000. */
    void fn_8007ACA8(MotionEventArgs &event);

    /* 0x1C */ int m_state;
    /* 0x20 */ UnkBitFlags_80014E04 m_flags;
    /* 0x24 */ float m_radius;
    /* 0x28 */ float m_timer;
};
CHECK_SIZEOF(ChaosBlast, 0x2C);

} // namespace Behavior
} // namespace Player

/* ChaosBlast's behaviour record (placeholder name, USA (GUPE8P) address 0x804AF894). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AF894;

#endif
