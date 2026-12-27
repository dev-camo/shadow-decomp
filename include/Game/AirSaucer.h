#ifndef GAME_AIRSAUCER_H
#define GAME_AIRSAUCER_H

#include "Game/AirSaucerPathFollower.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliList.h"
#include "Game/CharaColliMoveArgs.h"
#include "Game/GroundRecord.h"
#include "Game/PlayerBase.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/VehicleCharaColli.h"
#include "Game/AudioLoopHandle.h"
#include "Game/WeaponModel.h"
#include "Game/VehicleAttack.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {

/* Vehicle kind 7. The class name and bases come from RTTI. Method and member names,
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

    /* Bit numbers in m_moveFlags. Landing after a boost hop sets FLAG_GRIND_SETTLED
     * again and requests one vibration if the rider is still aboard. */
    enum MoveFlag {
        FLAG_APPLY_GRAVITY = 0,
        FLAG_GRINDING = 1,
        FLAG_GRIND_SETTLED = 2,
        FLAG_SKIP_COLLISION_MOVE = 3,
        FLAG_JUMP_REQUEST = 4,
        FLAG_BOOST_REQUEST = 5,
        FLAG_POSITION_SET = 6
    };

    explicit AirSaucer(int kind);
    virtual ~AirSaucer();

    /* Place the model, reset its tilt and initialize the tilt target five units
     * above the saucer. */
    virtual void SetPosition(const Vector3 *position, const UnkRotation3 *rotation);
    /* Starts at 10 health, builds the model, attack and idle probes, then installs
     * OnMoveWithSurface as the CharaColliMove callback. */
    virtual void fn_801B634C();
    virtual void OnCommand(CharCommand *command);
    /* While ridden, send the hit through m_attack if it exists and the target has a
     * damage callback. Otherwise treat it as a crash with base damage 2. */
    virtual void fn_801B6348(UnkHitArgs_801B6348 &args);
    virtual void Update(float dt);
    /* Starts the flying sound and replaces the two idle probes with a sphere. */
    virtual void fn_801B62C4(const boost::weak_ptr<CharInfo> &character);
    /* Stops the flying sound and restores the idle probes. */
    virtual void fn_801B6254();
    /* Returns true (TVehicleBase's returns false). */
    virtual bool fn_801B6234();
    /* Pass m_model to fn_800631D0, fn_800631AC, fn_80063178 (whose result fn_801B6214 returns),
     * fn_80063154, fn_80063130 and WeaponModel::SetMaterialParam (with the parameters that
     * SetMaterialParam gets); fn_801B6210 and fn_801B620C then switch the attack's collision object
     * off and on (DisableCollision and EnableCollision of m_vehicleAttack). */
    virtual void fn_801B6220();
    virtual void fn_801B621C();
    virtual bool fn_801B6214();
    virtual void fn_801B6210();
    virtual void fn_801B620C();
    virtual void SetMaterialParam(const MaterialParam *parameters);

    /* The hooks of the type's descriptor print "AirSaucer::Initialize" and
     * "AirSaucer::Finalize"; Initialize also sets the flag byte of vehicle kind 7 and adds seven
     * resources to the resource requests (RequestResourceByIndex). */
    static void Initialize();
    static void Finalize();
    /* Allocates a saucer for the vehicle kind and constructs it when the allocation succeeds
     * (name inferred). */
    static TVehicleBase *Create(int kind);

    /* The damage callback of the mounted probe: the result is ATTACK_RESULT_DESTROYED when the
     * health is zero or less after the hit, otherwise ATTACK_RESULT_DAMAGED. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Ignore surfaces tilted more than about five degrees from vertical and nearly
     * vertical flight. Scale damage by speed and the approach to the surface. */
    void ApplyCrashDamage(float damage, const Vector3 *position, const Vector3 *normal);
    /* When the result is ATTACK_RESULT_DAMAGED, double the base crash damage. No hit normal means
     * no crash. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Ramming damage is speed / 100 capped at 2, scaled by the approach angle when the
     * hit normal is available, then rounded down. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Damage of at least 1 triggers effect 0x17 even during the two-second cooldown.
     * Outside it, deduct the integer part and play the crash sound. The rider gets a
     * lighter vibration for hits above 0.3 and below 1. */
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
    /* Without a rider, keep 70% of the velocity per grounded update. Always returns false. */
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
    /* Replace both idle probes with a sphere and install OnDamage. */
    void CreateMountedProbe();
    /* Restore VH_COL_AIRSAUSER0.CCL and VH_COL_AIRSAUSER1.CCL. Clear the callback
     * and release the mounted probe. */
    void CreateIdleProbes();

    /* 0x09C */ VehicleCharaColli *m_charaColli;
    /* 0x0A0 */ AirSaucerPathFollower m_pathFollower;
    /* The ground probe (FindGround) that Update makes each frame. */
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
    /* Cleared at the end of each update; AccelerateInputCommand adds its vector. */
    /* 0x10C */ Vector3 m_input;
    /* 0x118 */ UnkRotation3 m_baseRotation;
    /* 0x124 */ Quat m_bodyTilt;
    /* 0x134 */ Quat m_groundTilt;
    /* 0x144 */ UnkBitFlags_80014E04 m_moveFlags;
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
CHECK_SIZEOF(Vehicle::AirSaucer, 0x180);

} // namespace Vehicle

#endif
