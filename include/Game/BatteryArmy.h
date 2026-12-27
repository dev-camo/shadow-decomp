#ifndef GAME_BATTERYARMY_H
#define GAME_BATTERYARMY_H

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

/* Vehicle::BatteryArmy (class name from RTTI, with CharInfo and Vehicle::TVehicleBase as its
 * bases): the vehicle for Kind::BatteryArmy, whose model is resource 0xC3. Update steps m_state: 0
 * becomes 1 at the next update. In state 1 (UpdateShooting) m_shotTimer counts down while bit 0 of
 * m_flags is set and Shoot runs when it is then 0 or less (Shoot fires only when m_frames[2] is
 * set); whenever fn_801B64F8 returns 0 or less, SendStartJump runs (it sends the command only when
 * the weak pointer at 0x80 can be locked) and the state becomes 2. In state 2 (Explode) every
 * update calls StartCrashEffect, passes Weapon::Kind::AntiAircraftRifle to SpawnScatteringWeapon
 * and calls fn_801B6944. Behaviour inferred. The method names marked "(name inferred)", s_name and
 * the member names that are not placeholders are inferred, and the pointer and reference spellings
 * of the parameters are inferred. */
class BatteryArmy : public TVehicleBase {
  public:
    explicit BatteryArmy(Kind::Id kind);
    virtual ~BatteryArmy();

    /* Calls TVehicleBase's. */
    virtual void SetPosition(const Vector3 *position, const UnkRotation3 *rotation);
    /* Copies the translation of the world matrix of m_frames[3] to position and m_angles.y to the
     * y of rotation, each only when the argument is not null. */
    virtual void GetPosition(Vector3 *position, UnkRotation3 *rotation);
    /* Passes 10 to fn_801B6570 and fn_801B6504, clears field_0xA4, the frames, their matrices,
     * the angles and the flags, builds m_model from model resource 0xC3 and selects its entry 0
     * (CreateModel), calls UpdateModel, passes the resources 0xEB and 0xEA to fn_801B641C and
     * fn_801B64B8 and calls SetUpAttack. */
    virtual void fn_801B634C();
    /* An AccelerateInputCommand (id 1) changes m_angles.x by 20 times
     * g_gameState.frameTime.character.time times its z in radians and m_angles.y by minus that
     * factor times twice its x in radians, keeps m_angles.x between -20 and 60 degrees and passes
     * sound 0x1013 to AudioManager::Play. A ControlVehicleCommand (id 0x15) with the value 6 sets
     * bit 0 of m_flags and clears m_shotTimer, 7 resets that bit, and 1 and 4 call SendStartJump.
     * Bit 1 of the command's flags is set for id 1 and for the values 1, 4, 6 and 7. */
    virtual void OnCommand(CharCommand *command);
    /* Counts m_damageTimer down to 0 while it is above 0, advances the model by dt (when there is
     * one), runs the update of m_state and calls UpdateModel. */
    virtual void Update(float dt);
    /* After TVehicleBase's: creates m_camera with OnCameraUpdate as its callback, requests the
     * camera (fn_801CED24), creates m_effect (effect 0xCC at m_position), resets bit 0 of m_flags
     * and clears m_shotTimer. */
    virtual void fn_801B62C4(const boost::weak_ptr<CharInfo> &character);
    /* After TVehicleBase's: clears ELEMENT_ACTIVE of m_effect and releases it when it has not
     * expired, withdraws the camera request (fn_801CEAD4), releases m_camera, resets bit 0 of
     * m_flags and clears m_shotTimer. The destructor runs the same steps without calling
     * TVehicleBase's fn_801B6254. */
    virtual void fn_801B6254();
    /* Return true, true and false (TVehicleBase's return false, false and true). */
    virtual bool fn_801B624C();
    virtual bool fn_801B6244();
    virtual bool fn_801B623C();

    /* The hooks of the type's descriptor print "BatteryArmy::Initialize" and
     * "BatteryArmy::Finalize"; Initialize also makes Kind::BatteryArmy available
     * (Vehicle::SetAvailable) and adds the resources 0xC3 and 0xC to the resource requests
     * (RequestResourceByIndex). */
    static void Initialize();
    static void Finalize();
    /* Allocates a battery for the vehicle kind and constructs it when the allocation succeeds
     * (name inferred). */
    static TVehicleBase *Create(Kind::Id kind);

    /* The update callback of m_camera (name inferred). When m_camera exists, sets its start point
     * to the translation of the world matrix of m_cameraFrame raised by 0.5 and its end point to
     * the point 200 units along the z axis of the world matrix of m_frames[2], then calls
     * UpdateAimEffect. */
    void OnCameraUpdate(CameraUpdateEventArgs &args);
    /* The damage callback of the probe's attack object (name inferred). In state 1, while
     * m_damageTimer is not above 0, an attack that is neither a jump nor a Chaos Blast takes its
     * damage from the health (fn_801B6510, which clamps it). When none is left (fn_801B64F8), the
     * attacker, when there is one, gets SCORE_BATTERY_ARMY and the result is
     * ATTACK_RESULT_DESTROYED. Otherwise a damage above 0.9 gives ATTACK_RESULT_DAMAGED: it shakes
     * the camera for 0.5 (when m_camera exists), makes the model blink (when there is one) and sets
     * m_damageTimer to 2. A smaller damage is taken as well, but the attack is blocked like all
     * others. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* When bit 1 of m_flags is clear and there is a model: finds the frames 0x7D2, 0x7D1, 0x7D0
     * and 0x7D3 (m_frames, keeping their modelling matrices; the found frames are not tested),
     * 0x7E4 (m_cameraFrame) and 0x7DA (field_0x1D4), and sets bit 1. Then, when there is a model,
     * places it at m_position, turned about y by m_rotation.y, and turns m_frames[0] about y by
     * m_angles.y and m_frames[1] about x by m_angles.x, each when it is set and before its kept
     * matrix (name inferred). */
    void UpdateModel();
    /* Installs OnDamage as the damage callback of the attack object (CreateAttack) of the probe
     * that fn_801B6380 returns, when that object exists, and sets its m_attackEnabled to false and
     * m_damageEnabled to true (name inferred). */
    void SetUpAttack();
    /* The update of state 1 (name inferred). */
    void UpdateShooting(float dt);
    /* The update of state 2 (name inferred; dt is not used). */
    void Explode(float dt);
    /* When resource 0xC is loaded (not null), starts the crash effect with it (SetEffectCrash3D_R),
     * raised by 12, and creates effect 0xA9 at the effect's position (name inferred). */
    void StartCrashEffect();
    /* Passes a new Player::StartJumpCommand (null when the allocation fails) to the ReceiveCommand
     * of the character info at 0x80 when that still exists (name inferred). */
    void SendStartJump();
    /* When m_frames[2] is set, asks what a bullet of Weapon::Kind::GunBattery would hit that flies
     * from there along the frame's z axis for at most 5 seconds (Weapon::Bullet::EstimateHit). When
     * it would hit something and m_effect has not expired, shows the effect at that place; when it
     * would hit nothing and m_effect has not expired, hides the effect (name inferred). */
    void UpdateAimEffect();
    /* When m_frames[2] is set, shoots a bullet of Weapon::Kind::GunBattery from there along the
     * frame's z axis (Weapon::Bullet::Create), passes the frame's world matrix, converted by
     * ToMatrix34, to Weapon::PlayShootEffect (the same kind) and kind 2 to fn_80169BB0. Returns
     * 0.2, the time to the next shot (name inferred). */
    float Shoot();

    /* 0x09C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* Cleared by fn_801B634C; no other use in this file. */
    /* 0x0A4 */ int field_0xA4;
    /* The frames 0x7D2, 0x7D1, 0x7D0 and 0x7D3 of the model, and their modelling matrices. */
    /* 0x0A8 */ RwFrame *m_frames[4];
    /* 0x0B8 */ RwMatrix m_frameMatrices[4];
    /* The angles of m_frames[0] about y (y) and of m_frames[1] about x (x), in radians. */
    /* 0x1B8 */ UnkRotation3 m_angles;
    /* 0x1C4 */ int m_state;
    /* Bit 0: set by ControlVehicleCommand 6 and reset by 7, by fn_801B62C4, by fn_801B6254 and by
     * the destructor; the battery shoots only while it is set. Bit 1: set once UpdateModel has
     * looked up the frames. fn_801B634C clears both. */
    /* 0x1C8 */ UnkBitFlags_80014E04 m_flags;
    /* 0x1CC */ float m_shotTimer;
    /* Set to 2 by OnDamage (see there); attacks are blocked while it is above 0. */
    /* 0x1D0 */ float m_damageTimer;
    /* 0x1D4 */ RwFrame *field_0x1D4;
    /* 0x1D8 */ RwFrame *m_cameraFrame;
    /* 0x1DC */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_camera;
    /* 0x1E4 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_cameraRequest;
    /* The effect 0xCC that fn_801B62C4 creates; UpdateAimEffect moves it. */
    /* 0x1EC */ boost::weak_ptr<Effect::System::EffectElement> m_effect;

    static const char *s_name;
};
CHECK_SIZEOF(Vehicle::BatteryArmy, 0x1F4);

} // namespace Vehicle

#endif
