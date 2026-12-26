#ifndef GAME_PLAYERBEHAVIORCHAOSCONTROL_H
#define GAME_PLAYERBEHAVIORCHAOSCONTROL_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/PlayerPath.h"
#include "Game/fn_80169BB0.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;

extern "C" {
/* Marks the command as received for the types 0x2-0x6, 0x101, 0x10B, 0x10D, 0x111-0x112,
 * 0x121-0x122, 0x129-0x12C, 0x12E, 0x131, and 0x134 (defined in PlayerBehaviorChaosControl.cpp).
 * command must be non-null (unchecked). */
void fn_8007C810(CharCommand *command);
}

namespace Player {
namespace Behavior {

/* Player::Behavior::ChaosControl (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the Chaos Control behaviour (0x3C bytes). m_mode, m_flags and m_time have their names from
 * the debug display of the E3 2005 prototype (G9SJ8P, 0x800969F0), which labels them "Mode", "flag"
 * and "time"; the other names are inferred. */
class ChaosControl : public Behavior {
  public:
    /* Leaves m_mode, m_speed and m_time uninitialized; Initialize() must run before Update(). */
    ChaosControl(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ChaosControl();
    /* Returns false if previousId == Type::ChaosControl or the status bit Slow is set. Otherwise,
     * if the status bit NoChaosPower is clear, clears m_flags, sets m_flags bit 3 and returns true
     * when g_gameState.currentStage.chaosControlSlowsTime is non-zero, or searches m_path
     * (Path::SearchChaosControlPath) and tests its start position via CanStartChaosControl. When
     * rejected after the check of the status bit Slow, plays sound 0x1B on m_player->m_sound and
     * returns false. m_player and m_sound must be non-null (unchecked). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters ChaosControl: sets the status bits KeepRotation and ChaosControl and resets OnGround,
     * calls m_player->SetInvincible(true) and g_gameState.currentStage.SetChaosControlActive(true),
     * plays STATE_CHAOS_CONTROL (blend 0.0f), installs fn_8007BA24 bound to a raw this pointer as
     * m_player->m_motionEventHandler (Finalize() must clear it before ChaosControl is destroyed),
     * zeros m_player->field_0x18 via Vector3::Clear, zeros m_speed and m_time, and enters state 4
     * (with fn_801D3888(2)) when m_flags bit 3 is set or turns the blending of m_path's directions
     * on (Path::SetRotationBlend) and enters state 0 (with fn_801D3888(1)) otherwise. Also starts
     * the camera work CAMERA_DEMO_CHAOS_CONTROL (Effect::StartCameraDemo) and calls
     * m_player->SetIgnoreCameraTranparent(field_0x54, true). m_player and referenced sub-tasks must
     * be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits ChaosControl: resets the status bits KeepRotation, ChaosControl and BehaviorAttack,
     * calls m_player->SetInvincible(false), g_gameState.currentStage.SetChaosControlActive(false),
     * m_player->m_motionEventHandler.Clear(), m_attack->End(), fn_8034DB60(m_effect),
     * Effect::StartSlow when bit 3 of m_flags is set or else Effect::StopChaosControl, and
     * Player::PlayerBase::SetIgnoreCameraTranparent(..., false). m_player and referenced sub-tasks
     * must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Forwards command to fn_8007C810; if the command is not marked as received yet and
     * command->m_type == 0x106, sets m_flags bit 1 and marks the command as received. command must
     * be non-null (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Advances ChaosControl through states 0-4. m_player and referenced sub-tasks must be non-null
     * (unchecked). */
    virtual void Update(float dt);
    /* Empty override of Behavior::PrintDebug. */
    virtual void PrintDebug();

    /* Allocates a ChaosControl for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Motion event callback bound to m_player->m_motionEventHandler: sets m_flags bit 2 when
     * event.eventId == 0x5000. */
    void fn_8007BA24(MotionEventArgs &event);
    /* Samples position, forward and up from m_path (Path::GetTransform) and updates
     * m_player->m_position and m_player->m_rotation (via fn_8040F364). */
    void fn_8007B9AC(float dt);

    /* 0x1C */ int m_mode;
    /* 0x20 */ UnkBitFlags_80014E04 m_flags;
    /* 0x24 */ Path m_path;
    /* 0x2C */ float m_speed;
    /* 0x30 */ float m_time;
    /* 0x34 */ boost::weak_ptr<Vibration::RequestHandle> m_effect;
};
CHECK_SIZEOF(ChaosControl, 0x3C);

extern const BehaviorDesc g_chaosControlBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
