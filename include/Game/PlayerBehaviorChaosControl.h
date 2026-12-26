#ifndef GAME_PLAYERBEHAVIORCHAOSCONTROL_H
#define GAME_PLAYERBEHAVIORCHAOSCONTROL_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkHandle_800ABCE8.h"
#include "Game/fn_80169BB0.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;
struct Vector3;

extern "C" {
/* Marks the command as received for the types 0x2-0x6, 0x101, 0x10B, 0x10D, 0x111-0x112,
 * 0x121-0x122, 0x129-0x12C, 0x12E, 0x131, and 0x134 (defined in PlayerBehaviorChaosControl.cpp).
 * command must be non-null (unchecked). */
void fn_8007C810(CharCommand *command);
/* Tests whether position is valid for starting Chaos Control (signature inferred from
 * Player::Behavior::ChaosControl::fn_802EB530). */
bool fn_80097050(const Vector3 *position);
}

namespace Player {
namespace Behavior {

/* Player::Behavior::ChaosControl (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the Chaos Control behaviour with id 0x1D (0x3C bytes). Parameter, helper and private
 * member names are inferred. */
class ChaosControl : public Behavior {
  public:
    /* Leaves m_state, m_speed and m_timer uninitialized; Initialize() must run before Update(). */
    ChaosControl(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ChaosControl();
    /* Returns false if previousId == 0x1D or the status bit Slow is set. Otherwise, if the status
     * bit NoChaosPower is clear, clears m_flags, sets m_flags bit 3 and returns true when
     * g_gameState.currentStage.chaosControlSlowsTime is non-zero, or binds m_handle via fn_800ABC68
     * and tests its start position via fn_80097050. When rejected after the check of the status bit
     * Slow, plays sound 0x1B on m_player->m_sound and returns false. m_player and m_sound must be
     * non-null (unchecked). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters ChaosControl: sets the status bits KeepRotation and ChaosControl and resets OnGround,
     * calls m_player->SetInvincible(true) and g_gameState.currentStage.SetChaosControlActive(true),
     * plays motion 0x25 (blend 0.0f), installs fn_8007BA24 bound to a raw this pointer as
     * m_player->m_motionEventHandler (fn_802EB454() must clear it before ChaosControl is
     * destroyed), zeros m_player->field_0x18 via Vector3::Clear, zeros m_speed and m_timer, and
     * enters state 4 (with fn_801D3888(2)) when m_flags bit 3 is set or configures m_handle via
     * fn_800ABAA4(true) and enters state 0 (with fn_801D3888(1)) otherwise. Also calls
     * fn_800A2D7C(m_effect, 1) and m_player->SetIgnoreCameraTranparent(field_0x54, true). m_player
     * and referenced sub-tasks must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits ChaosControl: resets the status bits KeepRotation, ChaosControl and BehaviorAttack,
     * calls m_player->SetInvincible(false), g_gameState.currentStage.SetChaosControlActive(false),
     * m_player->m_motionEventHandler.Clear(), fn_8007792C(m_attack), fn_8034DB60(m_effect),
     * fn_800A2A08/fn_800A2A30(m_effect) by m_flags bit 3, and
     * Player::PlayerBase::SetIgnoreCameraTranparent(..., false). m_player and referenced sub-tasks
     * must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Forwards command to fn_8007C810; if the command is not marked as received yet and
     * command->m_type == 0x106, sets m_flags bit 1 and marks the command as received. command must
     * be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Advances ChaosControl through states 0-4. m_player and referenced sub-tasks must be non-null
     * (unchecked). */
    virtual void Update(float dt);
    /* Empty override of Behavior::fn_80076CA4. */
    virtual void fn_80076CA4();

    /* Allocates a ChaosControl for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    /* Empty callback stored in the second slot of ChaosControl's behaviour record
     * (lbl_804AF9CC). */
    static void fn_8007B95C(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Motion event callback bound to m_player->m_motionEventHandler: sets m_flags bit 2 when
     * event.field_0x0 == 0x5000. */
    void fn_8007BA24(MotionEventArgs &event);
    /* Samples position, forward and up from m_handle via fn_800ABAE8 and updates
     * m_player->m_position and m_player->m_rotation (via fn_8040F364). */
    void fn_8007B9AC(float dt);

    /* 0x1C */ int m_state;
    /* 0x20 */ UnkBitFlags_80014E04 m_flags;
    /* 0x24 */ UnkHandle_800ABCE8 m_handle;
    /* 0x2C */ float m_speed;
    /* 0x30 */ float m_timer;
    /* 0x34 */ boost::weak_ptr<Vibration::RequestHandle> m_effect;
};
CHECK_SIZEOF(ChaosControl, 0x3C);

} // namespace Behavior
} // namespace Player

/* ChaosControl's behaviour record (placeholder name, USA (GUPE8P) address 0x804AF9CC). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AF9CC;

#endif
