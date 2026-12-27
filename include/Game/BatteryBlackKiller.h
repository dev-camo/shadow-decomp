#ifndef GAME_BATTERYBLACKKILLER_H
#define GAME_BATTERYBLACKKILLER_H

#include "Game/CameraModeUser.h"
#include "Game/CharaColliAttack.h"
#include "Game/EffectElement.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/GadgetModelInfo.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {

/* Vehicle::BatteryBlackKiller (class name from RTTI, with CharInfo and Vehicle::TVehicleBase as its
 * bases): the vehicle of the kind "BatteryBlackKiller" (vehicle kind 11), whose model is resource
 * 0xC4. Update steps m_state: 0 becomes 1 at the next update. In state 1 (UpdateShooting), when
 * m_shotTimer is above 0 the update subtracts dt from it and resets bit 0 of m_flags (set by
 * ControlVehicleCommand 6); otherwise, when that bit is set, Shoot runs (it fires only when
 * m_frames[2] is set) and its result (1) becomes m_shotTimer. A command 6 received while
 * m_shotTimer is above 0 therefore does not queue a shot. Whenever fn_801B64F8 returns 0 or less,
 * SendStartJump runs (it sends the command only when the weak pointer at 0x80 can be locked) and
 * the state becomes 2. In state 2 (Explode) every update calls StartCrashEffect, passes weapon kind
 * 0xF to SpawnScatteringWeapon and calls fn_801B6944. Behaviour inferred. The method names marked
 * "(name inferred)", s_name and the member names that are not placeholders are inferred, and the
 * pointer and reference spellings of the parameters are inferred. */
class BatteryBlackKiller : public TVehicleBase {
  public:
    explicit BatteryBlackKiller(int kind);
    virtual ~BatteryBlackKiller();

    /* Calls TVehicleBase's and then, when there is a model, places it at position, turned about y
     * by the y of rotation. */
    virtual void SetPosition(const Vector3 *position, const UnkRotation3 *rotation);
    /* Copies the translation of the world matrix of m_frames[3] to position and m_angles.y to the
     * y of rotation, each only when the argument is not null. */
    virtual void GetPosition(Vector3 *position, UnkRotation3 *rotation);
    /* Clears the flags, passes 10 to fn_801B6570 and fn_801B6504, clears the frames, their matrices
     * and the angles, builds m_model from model resource 0xC4, selects its entry 0 (CreateModel)
     * and calls its SetupMotion(0), EnableMotionYMove, EnableMotionLoop(0), RequestMotion(0),
     * SetupMotion(1), EnableMotionLoop(1), RequestMotion(1) and EnableMotionYMove in this order,
     * calls UpdateModel, passes the resources 0xE9 and 0xE8 to fn_801B641C and fn_801B64B8 and
     * calls SetUpAttack. */
    virtual void fn_801B634C();
    /* An AccelerateInputCommand (id 1) changes m_angles.x by 20 times
     * g_gameState.frameTime.character.time times its z in radians and m_angles.y by minus that
     * factor times twice its x in radians, keeps m_angles.x between -20 and 60 degrees and passes
     * sound 0x1016 to AudioManager::Play. A ControlVehicleCommand (id 0x15) with the value 6 sets
     * bit 0 of m_flags (which the next state-1 update resets if m_shotTimer is still above 0, so no
     * shot follows during reload), and 1 and 4 call SendStartJump. Bit 1 of the command's flags is
     * set for id 1 and for the values 1, 4, 6 and 7. */
    virtual void OnCommand(CharCommand *command);
    /* Counts m_damageTimer down to 0 while it is above 0, advances the model by dt (when there is
     * one), runs the update of m_state and calls UpdateModel. */
    virtual void Update(float dt);
    /* After TVehicleBase's: creates m_camera with OnCameraUpdate as its callback, requests the
     * camera (fn_801CED24) and creates m_effect (effect 0x17B at m_position). */
    virtual void fn_801B62C4(const boost::weak_ptr<CharInfo> &character);
    /* After TVehicleBase's: clears ELEMENT_ACTIVE of m_effect and releases it when it has not
     * expired, withdraws the camera request (fn_801CEAD4) and releases m_camera. The destructor
     * runs the same steps without calling TVehicleBase's fn_801B6254. */
    virtual void fn_801B6254();
    /* Return true, true and false (TVehicleBase's return false, false and true). */
    virtual bool fn_801B624C();
    virtual bool fn_801B6244();
    virtual bool fn_801B623C();

    /* The hooks of the type's descriptor print "BatteryBlackKiller::Initialize" and
     * "BatteryBlackKiller::Finalize"; Initialize also sets the flag byte of vehicle kind 11 and
     * adds the resources 0xC4 and 0x8 to the resource requests (RequestResourceByIndex). */
    static void Initialize();
    static void Finalize();
    /* Allocates a battery for the vehicle kind and constructs it when the allocation succeeds
     * (name inferred). */
    static TVehicleBase *Create(int kind);

    /* The update callback of m_camera (name inferred). When m_camera exists, sets its start point
     * to the translation of the world matrix of m_cameraFrame and its end point to the point 55
     * units along the z axis of the world matrix of m_frames[2], then calls UpdateAimEffect. */
    void OnCameraUpdate(CameraUpdateEventArgs &args);
    /* The second callback of the probe's attack object (name inferred). Its result
     * (param.field_0x54) is 5 unless m_state is 1, m_damageTimer is not above 0 and the attack
     * object of param.field_0x0 still exists and has none of the bits 0x12 of its field_0x40 set.
     * Then param.m_damage is subtracted from the float that fn_801B64F8 returns (fn_801B6510, which
     * clamps it), and the result is 3 when fn_801B64F8 then returns 0 or less (after the attack
     * object's owner, when that still exists, is passed to AddScore with
     * SCORE_BATTERY_BLACK_KILLER); otherwise it is 1 when param.m_damage is above 0, which also
     * shakes the camera for 0.5 (when m_camera exists), passes 1.0 to the model's StartBlink (when
     * there is a model) and sets m_damageTimer to 2, and 5 when it is not. */
    void OnAttack(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* When bit 1 of m_flags is clear and there is a model: finds the frames 0x7D2, 0x7D1, 0x7D0
     * and 0x7D3 (m_frames, keeping their modelling matrices; the found frames are not tested) and
     * 0x7E4 (m_cameraFrame), and sets bit 1. Then, when there is a model, places it at
     * m_position, turned about y by m_rotation.y, and turns m_frames[0] about y by m_angles.y and
     * m_frames[1] about x by m_angles.x, each when it is set and before its kept matrix (name
     * inferred). */
    void UpdateModel();
    /* Installs OnAttack as the second callback of the attack object (fn_800C4374) of the probe
     * that fn_801B6380 returns, when that object exists, and sets its field_0x54 to 0 and
     * field_0x55 to 1 (name inferred). */
    void SetUpAttack();
    /* The update of state 1 (name inferred). */
    void UpdateShooting(float dt);
    /* The update of state 2 (name inferred; dt is not used). */
    void Explode(float dt);
    /* When resource 0x8 is loaded (not null), starts the crash effect with it (SetEffectCrash3D_R),
     * raised by 10, and creates effect 0xB9 at the effect's position (name inferred). */
    void StartCrashEffect();
    /* Passes a new Player::StartJumpCommand (null when the allocation fails) to the ReceiveCommand
     * of the character info at 0x80 when that still exists. Its direction is the vector (0, 1, 1)
     * turned about y by m_angles.y and then by m_rotation (in the order m_rotateOrder), normalised
     * (Vector3::Normalized) (name inferred). */
    void SendStartJump();
    /* When m_frames[2] is set, passes the translation and the transformed z axis of its world
     * matrix to fn_80051AF0 (kind 0x1D, 5.0). When the result's field_0x34 is set and m_effect
     * has not expired, clears the effect's ELEMENT_FLAG_8 and moves it to the result's field_0x0;
     * when it is clear and m_effect has not expired, sets that flag (name inferred). */
    void UpdateAimEffect();
    /* When m_frames[2] is set, passes the translation and the transformed z axis of its world
     * matrix to fn_80051C34 (kind 0x1D), the world matrix converted by ToMatrix34 to fn_8005B84C
     * (kind 0x1D) and kind 3 to fn_80169BB0. Returns 1 (name inferred). */
    float Shoot();

    /* 0x09C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* The frames 0x7D2, 0x7D1, 0x7D0 and 0x7D3 of the model, and their modelling matrices. */
    /* 0x0A4 */ RwFrame *m_frames[4];
    /* 0x0B4 */ RwMatrix m_frameMatrices[4];
    /* The angles of m_frames[0] about y (y) and of m_frames[1] about x (x), in radians. */
    /* 0x1B4 */ UnkRotation3 m_angles;
    /* 0x1C0 */ int m_state;
    /* Bit 0: set by ControlVehicleCommand 6 and reset by UpdateShooting while m_shotTimer is above
     * 0; Shoot runs only while it is set. Bit 1: set once UpdateModel has looked up the frames.
     * fn_801B634C clears both. */
    /* 0x1C4 */ UnkBitFlags_80014E04 m_flags;
    /* 0x1C8 */ float m_shotTimer;
    /* Set to 2 by OnAttack (see there); attacks get the result 5 while it is above 0. */
    /* 0x1CC */ float m_damageTimer;
    /* 0x1D0 */ RwFrame *m_cameraFrame;
    /* 0x1D4 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_camera;
    /* 0x1DC */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_cameraRequest;
    /* The effect 0x17B that fn_801B62C4 creates; UpdateAimEffect moves it. */
    /* 0x1E4 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;

    static const char *s_name;
};
CHECK_SIZEOF(Vehicle::BatteryBlackKiller, 0x1EC);

} // namespace Vehicle

#endif
