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
 * object that fn_80074470 returns reports state 3 with a clear word at 0xC, Update starts the
 * demo: it calls fn_80175EEC with 4, sets motion 0x2E, takes over the camera with a CameraModeUser
 * that follows the NPC and calls fn_80204240 with the NPC's character id. When the camera motion
 * ends (or there is none), Update changes the NPC to behaviour 0; leaving the behaviour withdraws
 * the camera request and calls fn_80175EEC with 3 and fn_80204214. The member names m_motion,
 * m_time, m_speed and m_cameraMode follow the same camera demo in Game/PlayerEffect.cpp; the
 * method names other than the base's are inferred or placeholders.
 *
 * Unchecked contracts: m_player, its field_0x22C (Executer) and field_0x230 (PlayerMotion) must be
 * live while the behaviour updates, and fn_80074470 and fn_800122D4 must return live objects. The
 * camera code dereferences m_npc without a check, so the player must be a Player::Npc::Npc whenever
 * the demo starts or the camera calls back, and its character id (field_0x64) must be 0 to 19,
 * the size of the motion table that fn_801FC614 indexes. The constructor leaves field_0x30, m_time
 * and m_speed uninitialised, so fn_802EB4B8 must run before Update (Player::Executer calls it when
 * it changes to the behaviour). The callbacks bind the raw this pointer: the camera mode in
 * m_cameraMode must not call them after the behaviour is destroyed (the destructor only releases
 * the shared pointer and does not withdraw the camera request). */
class FirstMeet : public Behavior {
  public:
    FirstMeet(const boost::shared_ptr<PlayerBase> &player);
    virtual ~FirstMeet();
    /* Returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Clears field_0x30 (the demo has not started). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Ends the demo (fn_801FCAFC). */
    virtual void fn_802EB454(int nextId);
    /* Empty override. */
    virtual void fn_80072420(CharCommand *command);
    /* Starts the demo when it has not started and fn_801FCBC0 returns true, runs the player's
     * per-frame updates (fn_80079720, fn_8009728C), sets m_speed to 60 * dt and, while the demo
     * runs, advances m_time with fn_80011B7C; when the motion is null or reaches its end, it
     * changes the player to behaviour 0. */
    virtual void Update(float dt);

    /* Applies the camera motion at m_time to m_cameraMode, placed by a matrix built from the
     * NPC's position, the matrix at 0x1E4 and its rotation, lowered by fn_80073814 (same as
     * CameraDemo's fn_800A6DF4; does nothing while m_motion is null). */
    void fn_801FBF00();
    /* The camera callbacks; both call fn_801FBF00 (names inferred from the event types). */
    void OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args);
    void OnSwitch(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    /* Looks up the camera motion for the NPC's character id (none for a negative table entry,
     * which leaves the camera untouched), creates m_cameraMode with both callbacks, starts
     * m_time at the motion's start time and requests the camera with fn_801CED24. */
    void fn_801FC614();
    /* When the demo runs: clears field_0x30, withdraws the camera request (fn_801CEAD4) and calls
     * fn_80175EEC with 3 and false and fn_80204214. */
    void fn_801FCAFC();
    /* Sets field_0x30, calls fn_80175EEC with 4 and false, sets motion 0x2E, calls fn_801FC614
     * and fn_80204240 with the NPC's character id. */
    void fn_801FCB4C();
    /* True when the object that fn_80074470 returns has 3 in its word at 0x8 and 0 in its word
     * at 0xC (behaviour from its body; the meaning of the state is not known). The body does not
     * read this; whether it is a member, and its const qualifier, are inferred from the call in
     * Update, which leaves this in r3. */
    bool fn_801FCBC0() const;

    /* Allocates a FirstMeet for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

    /* 0x1C */ boost::shared_ptr<Npc::Npc> m_npc;
    /* 0x24 */ UnkCameraMotion_80012510 *m_motion;
    /* 0x28 */ float m_time;
    /* 0x2C */ float m_speed;
    /* Set while the demo runs (fn_801FCB4C sets it; fn_801FCAFC and fn_802EB4B8 clear it). */
    /* 0x30 */ bool field_0x30;
    /* 0x34 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x3C */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_cameraMode;
};
CHECK_SIZEOF(FirstMeet, 0x44);

} // namespace Behavior
} // namespace Player

/* FirstMeet's behaviour record (placeholder name, USA GUPE8P address 0x804EC024). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804EC024;

#endif
