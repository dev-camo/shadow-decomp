#ifndef GAME_PLAYERBEHAVIORFIRSTMEET_H
#define GAME_PLAYERBEHAVIORFIRSTMEET_H

#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Npc {
class Npc;
} // namespace Npc

namespace Behavior {

/* Player::Behavior::FirstMeet (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the NPC behaviour with id 0x24 that plays a camera motion when the NPC is first met. Its
 * constructor stores the dynamic_pointer_cast of the player to Player::Npc::Npc at 0x1C. Once the
 * running stage action is StageAction::Play and none is requested, Update starts the demo: it calls
 * fn_80175EEC with StageAction::Event, sets motion 0x2E, sets up the camera (StartCamera: nothing
 * when the motion table's entry for the NPC's character id is negative; otherwise a CameraModeUser
 * that follows the NPC, requested from the stage camera manager, which takes the camera only when
 * that manager is found) and calls fn_80204240 with the NPC's character id. When the camera motion
 * ends (or there is none), Update requests behaviour 0 from the Executer (fn_800A7F14); the NPC
 * stays in FirstMeet when the factory returns no behaviour for id 0 or the new behaviour's
 * fn_802EB530 refuses entry. Update repeats the request only on a frame where the condition holds
 * again: every frame while the motion is null, but fn_80011B7C can wrap a looping motion's time
 * (USA 0x80011BF8) while reporting the end, so the next request waits until the end is reached
 * again. Leaving the behaviour after the demo started withdraws the camera request and calls
 * fn_80175EEC with StageAction::Play and fn_80204214. The member names m_motion, m_time, m_speed
 * and m_cameraMode follow the same camera demo in Game/PlayerEffect.cpp; the method names other
 * than the base's and m_demoStarted are inferred from their bodies.
 *
 * Unchecked contracts: m_player, its field_0x22C (Executer) and field_0x230 (PlayerMotion) must be
 * live while the behaviour updates, and UnkManager_80074470::Instance and
 * ResourceManager::Instance must return live objects. The camera code dereferences
 * m_npc without a check, so the player must be a Player::Npc::Npc whenever the demo starts or the
 * camera calls back, and its character must be 0 to 19, the size of the motion table that
 * StartCamera indexes. The demo then passes the same id to fn_80204240 whether or not the table
 * gives a camera motion; when that call creates the name display (no display exists yet), the id
 * must also be 1 to 12, the entries of the display's project table that hold a path. UpdateCamera
 * calls fn_80073814, which reads the NPC's pointer at 0x290 without a check. The motion that
 * ResourceManager::GetCameraMotion returns is not owned: it must stay live while Update
 * and the callbacks read it. StartCamera requests the camera even when fn_80009704 returns an empty
 * mode (it only skips installing the callbacks), and fn_801CED24 reads the mode's word at 0xA0
 * without a check, so the mode must be non-null; the request is registered only when fn_801CED24
 * finds the stage camera manager for that word, and fn_801CEAD4 removes it only when it is still
 * live and that manager is found. The constructor leaves m_demoStarted, m_time and m_speed
 * uninitialised, so Initialize must run before Update (Player::Executer calls it when it changes to
 * the behaviour). The callbacks bind the raw this pointer: the camera mode in m_cameraMode must not
 * call them after the behaviour is destroyed (the destructor only releases the shared pointer and
 * does not withdraw the camera request). */
class FirstMeet : public Behavior {
  public:
    FirstMeet(const boost::shared_ptr<PlayerBase> &player);
    virtual ~FirstMeet();
    /* Returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Clears m_demoStarted (the demo has not started). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Ends the demo (EndDemo). */
    virtual void fn_802EB454(int nextId);
    /* Empty override. */
    virtual void fn_80072420(CharCommand *command);
    /* Starts the demo when it has not started and CanStartDemo returns true, runs the player's
     * per-frame updates (fn_80079720, fn_8009728C), sets m_speed to 60 * dt and, while the demo
     * runs, advances m_time with fn_80011B7C; when the motion is null or reaches its end, it
     * requests behaviour 0 through the Executer's fn_800A7F14, which may refuse it (see the class
     * comment). */
    virtual void Update(float dt);

    /* Applies the camera motion at m_time to m_cameraMode, placed by a matrix built from the
     * NPC's position, the matrix at 0x1E4 and its rotation, lowered by fn_80073814 (same as
     * CameraDemo's fn_800A6DF4; does nothing while m_motion is null). */
    void UpdateCamera();
    /* The camera callbacks; both call UpdateCamera (names inferred from the event types). */
    void OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args);
    void OnSwitch(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    /* Looks up the camera motion for the NPC's character id; a negative table entry returns at
     * once and leaves the camera untouched. Otherwise it stores the motion, creates m_cameraMode
     * (installing both callbacks only when it is non-null), starts m_time at the motion's start
     * time when the motion is non-null (m_time is left unchanged otherwise) and requests the
     * camera with fn_801CED24 (see the class comment for the mode it needs). */
    void StartCamera();
    /* Only when the demo started (m_demoStarted): clears m_demoStarted, withdraws the camera
     * request (fn_801CEAD4, which removes it only when it is live and its manager is found) and
     * calls fn_80175EEC with StageAction::Play and false and fn_80204214. */
    void EndDemo();
    /* Sets m_demoStarted, calls fn_80175EEC with StageAction::Event and false, sets motion 0x2E,
     * calls StartCamera and fn_80204240 with the NPC's character id. */
    void StartDemo();
    /* True when the running stage action is StageAction::Play and none is requested (behaviour from
     * its body). The body does not read this; whether it is a member, and its const qualifier, are
     * inferred from the call in Update, which leaves this in r3. */
    bool CanStartDemo() const;

    /* Allocates a FirstMeet for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

    /* 0x1C */ boost::shared_ptr<Npc::Npc> m_npc;
    /* 0x24 */ UnkCameraMotion_80012510 *m_motion;
    /* 0x28 */ float m_time;
    /* 0x2C */ float m_speed;
    /* Set while the demo runs (StartDemo sets it; EndDemo and Initialize clear it). */
    /* 0x30 */ bool m_demoStarted;
    /* 0x34 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x3C */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_cameraMode;
};
CHECK_SIZEOF(FirstMeet, 0x44);

} // namespace Behavior
} // namespace Player

/* FirstMeet's behaviour record (placeholder name, USA GUPE8P address 0x804EC024). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804EC024;

#endif
