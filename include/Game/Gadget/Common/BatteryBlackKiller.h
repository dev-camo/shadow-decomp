#ifndef GAME_GADGET_COMMON_BATTERYBLACKKILLER_H
#define GAME_GADGET_COMMON_BATTERYBLACKKILLER_H

#include "Game/Camera/CameraModeUser.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Camera/ExternalCameraRequest.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Vehicle/VehicleBase.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {

/* Vehicle::BatteryBlackKiller (class name from RTTI, with CharInfo and Vehicle::TVehicleBase as its
 * bases): the vehicle for Kind::BatteryBlackKiller, whose model is that of BATTERYBK.BIN. In
 * STATE_INTACT (UpdateShooting), when m_shotTimer is above 0 the update subtracts dt from it and
 * clears FLAG_SHOOT (set when the attack button is pressed); otherwise, when that flag is set,
 * Shoot runs (it fires only when m_frames[2] is set) and its result (1) becomes m_shotTimer.
 * Pressing the button while m_shotTimer is above 0 therefore does not queue a shot. Whenever
 * GetHealth returns 0 or less, SendStartJump runs (it sends the command only when there is a
 * driver) and the state becomes STATE_EXPLODING. In that state (Explode) every update calls
 * StartCrashEffect, passes Weapon::Kind::BlackBarrel to SpawnScatteringWeapon and calls Finish.
 * Behaviour inferred. The method names marked "(name inferred)", s_name and the member names that
 * are not placeholders are inferred, and the pointer and reference spellings of the parameters are
 * inferred. */
class BatteryBlackKiller : public TVehicleBase {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0, /* until the first update */
        STATE_INTACT = 1,
        STATE_EXPLODING = 2 /* no health is left */
    };

    /* Flag bits (names inferred). OnStart clears both. */
    enum Flag {
        /* The attack button has been pressed (OnCommand). UpdateShooting clears it while
         * m_shotTimer is above 0. */
        FLAG_SHOOT = 0,
        FLAG_FRAMES_FOUND = 1 /* UpdateModel has looked up the frames */
    };

    explicit BatteryBlackKiller(Kind::Id kind);
    virtual ~BatteryBlackKiller();

    /* Calls TVehicleBase's and then, when there is a model, places it at position, turned about y
     * by the y of rotation. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Copies the translation of the world matrix of m_frames[3] to position and m_angles.y to the
     * y of rotation, each only when the argument is not null. */
    virtual void GetSeatTransform(Vector3 *position, Angle3 *rotation);
    /* Clears the flags, passes 10 to SetMaxHealth and SetHealth, clears the frames, their matrices
     * and the angles, builds m_model from BATTERYBK.BIN, selects its entry 0 (CreateModel) and
     * calls its SetupMotion(0), EnableMotionYMove, EnableMotionLoop(0), RequestMotion(0),
     * SetupMotion(1), EnableMotionLoop(1), RequestMotion(1) and EnableMotionYMove in this order,
     * calls UpdateModel, passes BATTERYBK_COL_RIDE.CCL and BATTERYBK_COL_HIT.CCL to CreateRideColli
     * and CreateHitColli and calls SetUpAttack. */
    virtual void OnStart();
    /* An AccelerateInputCommand changes m_angles.x by 20 times g_gameState.frameTime.character.time
     * times its z in radians and m_angles.y by minus that factor times twice its x in radians,
     * keeps m_angles.x between -20 and 60 degrees and passes SE_CN22_BKROTATE to
     * AudioManager::Play. A ControlVehicleCommand with CONTROL_ATTACK_PRESSED sets FLAG_SHOOT
     * (which the next update in STATE_INTACT clears if m_shotTimer is still above 0, so no shot
     * follows during reload), and CONTROL_GET_OFF and CONTROL_ACTION_PRESSED call SendStartJump.
     * These commands and CONTROL_ATTACK_RELEASED are marked as received. */
    virtual void OnCommand(CharCommand *command);
    /* Counts m_damageTimer down to 0 while it is above 0, advances the model by dt (when there is
     * one), runs the update of m_state and calls UpdateModel. */
    virtual void Update(float dt);
    /* After TVehicleBase's: creates m_camera with OnCameraUpdate as its callback, requests the
     * camera (PJSCamera::CreateExternalCameraRequest) and creates m_effect (COMMON_EFFECT_CURSOR_BK
     * at m_position). */
    virtual void StartDriving(const boost::weak_ptr<CharInfo> &character);
    /* After TVehicleBase's: clears ELEMENT_ACTIVE of m_effect and releases it when it has not
     * expired, releases the camera request and releases m_camera. The destructor runs the same
     * steps without calling TVehicleBase's StopDriving. */
    virtual void StopDriving();
    /* Return true, true and false (TVehicleBase's return false, false and true). */
    virtual bool HasWeapon();
    virtual bool UsesInputWithoutCamera();
    virtual bool IsMobile();

    /* The hooks of the type's descriptor print "BatteryBlackKiller::Initialize" and
     * "BatteryBlackKiller::Finalize"; Initialize also makes Kind::BatteryBlackKiller available
     * (Vehicle::SetAvailable) and adds BATTERYBK.BIN and BATTERYBK_CRSH.DFF to the resource
     * requests (RequestResourceByIndex). */
    static void Initialize();
    static void Finalize();
    /* Allocates a battery for the vehicle kind and constructs it when the allocation succeeds
     * (name inferred). */
    static TVehicleBase *Create(Kind::Id kind);

    /* The update callback of m_camera (name inferred). When m_camera exists, sets its eye to the
     * translation of the world matrix of m_cameraFrame and its look point to the point 55 units
     * along the z axis of the world matrix of m_frames[2], then calls UpdateAimEffect. */
    void OnCameraUpdate(CameraUpdateEventArgs &args);
    /* The damage callback of the attack object of GetHitColli (name inferred). In STATE_INTACT,
     * while m_damageTimer is not above 0, an attack that is neither a jump nor a Chaos Blast takes
     * its damage from the health (AddHealth, which clamps it). When none is left (GetHealth), the
     * attacker, when there is one, gets SCORE_BATTERY_BLACK_KILLER and the result is
     * ATTACK_RESULT_DESTROYED. Otherwise a damage above 0 gives ATTACK_RESULT_DAMAGED: it shakes
     * the camera for 0.5 (when m_camera exists), makes the model blink (when there is one) and sets
     * m_damageTimer to 2. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* When FLAG_FRAMES_FOUND is clear and there is a model: finds the frames 0x7D2, 0x7D1, 0x7D0
     * and 0x7D3 (m_frames, keeping their modelling matrices; the found frames are not tested) and
     * 0x7E4 (m_cameraFrame), and sets the flag. Then, when there is a model, places it at
     * m_position, turned about y by m_rotation.y, and turns m_frames[0] about y by m_angles.y and
     * m_frames[1] about x by m_angles.x, each when it is set and before its kept matrix (name
     * inferred). */
    void UpdateModel();
    /* Installs OnDamage as the damage callback of the attack object (CreateAttack) of GetHitColli,
     * when that collision object exists, and sets its m_attackEnabled to false and m_damageEnabled
     * to true (name inferred). */
    void SetUpAttack();
    /* The update of STATE_INTACT (name inferred). */
    void UpdateShooting(float dt);
    /* The update of STATE_EXPLODING (name inferred; dt is not used). */
    void Explode(float dt);
    /* When BATTERYBK_CRSH.DFF is loaded (not null), starts the crash effect with it
     * (SetEffectCrash3D_R), raised by 10, and creates COMMON_EFFECT_BKBROBJ at the effect's
     * position (name inferred). */
    void StartCrashEffect();
    /* Passes a new Player::StartJumpCommand (null when the allocation fails) to the ReceiveCommand
     * of the character info at 0x80 when that still exists. Its direction is the vector (0, 1, 1)
     * turned about y by m_angles.y and then by m_rotation (in the order m_rotateOrder), normalised
     * (Vector3::Normalized) (name inferred). */
    void SendStartJump();
    /* When m_frames[2] is set, asks what a bullet of Weapon::Kind::BKBattery would hit that flies
     * from there along the frame's z axis for at most 5 seconds (Weapon::Bullet::EstimateHit). When
     * it would hit something and m_effect has not expired, shows the effect at that place; when it
     * would hit nothing and m_effect has not expired, hides the effect (name inferred). */
    void UpdateAimEffect();
    /* When m_frames[2] is set, shoots a bullet of Weapon::Kind::BKBattery from there along the
     * frame's z axis (Weapon::Bullet::Create), passes the frame's world matrix, converted by
     * ToMatrix34, to Weapon::PlayShootEffect (the same kind) and the preset 3 to
     * GadgetUtility::StartVibration. Returns 1 (name inferred). */
    float Shoot();

    /* 0x09C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* The frames 0x7D2, 0x7D1, 0x7D0 and 0x7D3 of the model, and their modelling matrices. */
    /* 0x0A4 */ RwFrame *m_frames[4];
    /* 0x0B4 */ RwMatrix m_frameMatrices[4];
    /* The angles of m_frames[0] about y (y) and of m_frames[1] about x (x), in radians. */
    /* 0x1B4 */ Angle3 m_angles;
    /* 0x1C0 */ State m_state;
    /* 0x1C4 */ BitSet32 m_flags; /* Flag bits */
    /* 0x1C8 */ float m_shotTimer;
    /* Set to 2 by OnDamage (see there); attacks are blocked while it is above 0. */
    /* 0x1CC */ float m_damageTimer;
    /* 0x1D0 */ RwFrame *m_cameraFrame;
    /* 0x1D4 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_camera;
    /* 0x1DC */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_cameraRequest;
    /* The COMMON_EFFECT_CURSOR_BK that StartDriving creates; UpdateAimEffect moves it. */
    /* 0x1E4 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;

    static const char *s_name;
};
CHECK_SIZEOF_GC(Vehicle::BatteryBlackKiller, 0x1EC);
CHECK_SIZEOF_PS2(Vehicle::BatteryBlackKiller, 0x220);

} // namespace Vehicle

#endif
