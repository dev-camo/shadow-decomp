#ifndef GAME_PLAYER_NPC_PLAYERBEHAVIORFIRSTMEET_H
#define GAME_PLAYER_NPC_PLAYERBEHAVIORFIRSTMEET_H

#include "Game/Camera/CameraModeUser.h"
#include "Game/Camera/ExternalCameraRequest.h"
#include "Game/Player/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

struct KeyFrameMotion;

class CharCommand;

namespace Player {
namespace Npc {
class Npc;
} // namespace Npc

namespace Behavior {

/* Player::Behavior::FirstMeet (class name from RTTI): a camera motion shows an NPC when the player
 * meets its character for the first time, 0x44 bytes. The names of its functions and members are
 * inferred. m_motion, m_frame, m_speed and m_cameraMode are called as in the camera work of
 * PlayerEffect.cpp. */
class FirstMeet : public Behavior {
  public:
    FirstMeet(const boost::shared_ptr<PlayerBase> &player);
    virtual ~FirstMeet();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Ends the demo. */
    virtual void Finalize(Type::Id nextId);
    /* Empty. */
    virtual void OnCommand(CharCommand *command);
    /* Starts the demo as soon as it can start, and advances the camera motion. Requests Idle at the
     * end of the motion, or at once when the character has none. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

  private:
    /* Gives the camera its place in the motion at m_frame, relative to the NPC's feet and rotation.
     * Does nothing without a motion. */
    void UpdateCamera();
    /* The callbacks of m_cameraMode; both only call UpdateCamera. */
    void OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args);
    void OnSwitchOn(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    /* Requests a camera for the character's motion. Does nothing when it has none. */
    void StartCamera();
    /* Withdraws the camera, requests StageAction::Play and removes the name (CloseNpcNameDisplay).
     * Does nothing when the demo has not started. */
    void EndDemo();
    /* Requests StageAction::Event, plays STATE_FIRST_MEET (blend 0.0f), starts the camera and shows
     * the character's name (OpenNpcNameDisplay). */
    void StartDemo();
    /* Whether StageAction::Play runs and nothing else is requested. That this is a const member is
     * inferred from the call, which passes the object. */
    bool CanStartDemo() const;

    /* 0x1C */ boost::shared_ptr<Npc::Npc> m_npc; /* the same character as m_player */
    /* 0x24 */ KeyFrameMotion *m_motion;
    /* 0x28 */ float m_frame; /* of the motion */
    /* 0x2C */ float m_speed; /* frames that Update adds to m_frame */
    /* 0x30 */ bool m_demoStarted;
    /* 0x34 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x3C */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_cameraMode;
};
CHECK_SIZEOF(FirstMeet, 0x44);

extern const BehaviorDesc g_firstMeetBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
