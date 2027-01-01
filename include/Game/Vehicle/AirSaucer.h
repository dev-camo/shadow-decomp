#ifndef GAME_VEHICLE_AIRSAUCER_H
#define GAME_VEHICLE_AIRSAUCER_H

#include "Game/Vehicle/AirSaucerPathFollower.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliList.h"
#include "Game/Collision/CharaColliMoveArgs.h"
#include "Game/Player/GroundRecord.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Vehicle/VehicleBase.h"
#include "Game/System/BitSet.h"
#include "Game/Vehicle/VehicleCharaColli.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Vehicle/VehicleAttack.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {

/* Kind::AirSaucer. The class name and bases come from RTTI. Method and member names,
 * pointer and reference spellings, and the names of the states and flags are inferred. */
class AirSaucer : public TVehicleBase {
  public:
    /* Update switches on a word on GameCube. PS2 (SLUS-21261) reads the same state
     * with lbu at 0x41B62C and initializes it with sb at 0x41CBF4. */
    enum State {
        STATE_IDLE = 0,
        STATE_RIDE = 1,
        STATE_JUMP_START = 2,
        STATE_JUMP = 3,
        STATE_DOUBLE_JUMP = 4,
        STATE_GRIND_START = 5,
        STATE_GRIND = 6
    };

    /* Bit numbers in m_moveFlags. Landing after a boost hop sets FLAG_GRIND_SETTLED again and
     * requests one vibration if the driver is still aboard. */
    enum MoveFlag {
        FLAG_APPLY_GRAVITY = 0,
        FLAG_GRINDING = 1,
        FLAG_GRIND_SETTLED = 2,
        FLAG_SKIP_COLLISION_MOVE = 3,
        FLAG_JUMP_REQUEST = 4,
        FLAG_BOOST_REQUEST = 5,
        FLAG_POSITION_SET = 6
    };

    explicit AirSaucer(Kind::Id kind);
    virtual ~AirSaucer();

    /* Place the model, reset its tilt and initialize the tilt target five units
     * above the saucer. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Starts at 10 health, creates the model, the attack and the collision objects, then installs
     * OnMoveWithSurface as the CharaColliMove callback. */
    virtual void OnStart();
    virtual void OnCommand(CharCommand *command);
    /* While ridden, send the hit through m_attack if it exists and the target has a
     * damage callback. Otherwise treat it as a crash with base damage 2. */
    virtual void OnCollision(CollisionEventArgs &args);
    virtual void Update(float dt);
    /* Starts the flying sound and calls CreateDrivenColli. */
    virtual void StartDriving(const boost::weak_ptr<CharInfo> &character);
    /* Stops the flying sound and calls CreateIdleColli. */
    virtual void StopDriving();
    /* Returns true (TVehicleBase's returns false). */
    virtual bool DisappearsWhenIdle();
    /* Pass StartBlink, StopBlink, IsBlinking, Hide, Show and SetMaterialParam on to m_model. Hide
     * and Show also switch the attack's collision object off and on (DisableCollision and
     * EnableCollision of m_vehicleAttack). */
    virtual void StartBlink();
    virtual void StopBlink();
    virtual bool IsBlinking();
    virtual void Hide();
    virtual void Show();
    virtual void SetMaterialParam(const MaterialParam *parameters);

    /* The hooks of the type's descriptor print "AirSaucer::Initialize" and "AirSaucer::Finalize";
     * Initialize also makes Kind::AirSaucer available (Vehicle::SetAvailable) and adds seven
     * resources to the resource requests (RequestResourceByIndex). */
    static void Initialize();
    static void Finalize();
    /* Allocates a saucer for the vehicle kind and constructs it when the allocation succeeds
     * (name inferred). */
    static TVehicleBase *Create(Kind::Id kind);

    /* The damage callback of m_vehicleAttack: the result is ATTACK_RESULT_DESTROYED when the health
     * is zero or less after the hit, otherwise ATTACK_RESULT_DAMAGED. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Ignore surfaces tilted more than about five degrees from vertical and nearly
     * vertical flight. Scale damage by speed and the approach to the surface. */
    void ApplyCrashDamage(const Vector3 *position, const Vector3 *normal, float damage);
    /* When the result is ATTACK_RESULT_DAMAGED, double the base crash damage. No hit normal means
     * no crash. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Ramming damage is speed / 100 capped at 2, scaled by the approach angle when the
     * hit normal is available, then rounded down. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Damage of at least 1 triggers COMMON_EFFECT_VEHICLE_HIT even during the two-second cooldown.
     * Outside it, deduct the integer part and play the crash sound. The driver gets a lighter
     * vibration for hits above 0.3 and below 1. */
    void ApplyDamage(float damage, const Vector3 *position, const Vector3 *direction);
    /* Create the attack object of the vehicle's sweep with OnHitBefore and OnHitAfter. */
    void CreateSweepAttack();
    /* Replace the model and let the vehicle's effect task follow node 9000. */
    void CreateModel();
    /* Matching workaround: the inline cleanup is inferred. Both the destructor and
     * CreateModel delete and clear m_model. CreateModel tests it twice in USA (GUPE8P)
     * at 0x801AFF9C and 0x801AFFA0 and on PS2 (SLUS-21261) at 0x419E04 and 0x419E0C.
     * The setup call at 0x801B25F8 stays out of line. Revisit if a separate copy turns up. */
    void ReleaseModel();
    /* Without a driver, keep 70% of the velocity per grounded update. Always returns false. */
    bool SlowWhenIdle(float dt);
    /* The slope slows the saucer uphill and accelerates it downhill. A separate brake
     * brings speeds above 360 back toward 360. */
    void UpdateGrindSpeed(float dt);
    void UpdateGrindPose(float dt);
    /* Check whether the saucer can land on the nearest rail from above. */
    bool TryStartGrind(float dt);
    void UpdateGroundTilt(float dt);
    void UpdateBodyTilt(float dt);
    void TurnTowardInput(float dt, const Vector3 *input);
    void UpdateTiltTarget(float dt);
    void IntegrateMotion(float dt);
    /* Follow the surface's movement and yaw. Unless FLAG_SKIP_COLLISION_MOVE is set,
     * check the motion against other colliders, ignoring the surface if it still exists. */
    void OnMoveWithSurface(CharaColliMoveArgs &args);
    void MoveWithCollision(float dt);
    /* The collision objects of a driven saucer: HitColli is a sphere, which m_vehicleAttack uses
     * too, with OnDamage as its damage callback, and there is no RideColli. */
    void CreateDrivenColli();
    /* Without a driver: VH_COL_AIRSAUSER0.CCL (RideColli) and VH_COL_AIRSAUSER1.CCL (HitColli).
     * m_vehicleAttack lets go of the sphere and the callback. */
    void CreateIdleColli();

    /* 0x09C */ VehicleCharaColli *m_charaColli;
    /* 0x0A0 */ AirSaucerPathFollower m_pathFollower;
    /* The ground below the saucer, for its shadow. */
    /* 0x0A4 */ GroundRecord m_ground;
    /* 0x0CC */ WeaponModel *m_model;
    /* 0x0D0 */ Attack m_vehicleAttack;
    /* 0x0D4 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x0DC */ Vector3 m_up;
    /* 0x0E8 */ Vector3 m_railForward;
    /* 0x0F4 */ Vector3 m_railUp;
    /* 0x100 */ float m_grindSpeed;
    /* 0x104 */ float m_grindWaitTimer;
    /* Counts down during the half-second hop that accompanies a speed boost. */
    /* 0x108 */ float m_grindHopTimer;
    /* Cleared at the end of each update; AccelerateInputCommand adds its direction. */
    /* 0x10C */ Vector3 m_input;
    /* 0x118 */ Angle3 m_baseRotation;
    /* 0x124 */ Quat m_bodyTilt;
    /* 0x134 */ Quat m_groundTilt;
    /* 0x144 */ BitSet32 m_moveFlags;
    /* The body tilts toward this point as it follows the moving saucer. */
    /* 0x148 */ Vector3 m_tiltTarget;
    /* 0x154 */ float m_turnDamping;
    /* 0x158 */ u8 field_0x158[0x15C - 0x158];
    /* Blink and ignore further health loss while this counts down. */
    /* 0x15C */ float m_damageTimer;
    /* 0x160 */ AudioLoopHandle m_flyingSound;
    /* 0x17C */ State m_state;

    static const char *s_name;
};
CHECK_SIZEOF_GC(Vehicle::AirSaucer, 0x180);
CHECK_SIZEOF_PS2(Vehicle::AirSaucer, 0x200);

} // namespace Vehicle

#endif
