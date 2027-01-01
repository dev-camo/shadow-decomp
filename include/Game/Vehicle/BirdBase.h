#ifndef GAME_VEHICLE_BIRDBASE_H
#define GAME_VEHICLE_BIRDBASE_H

#include "Game/Vehicle/VehicleBase.h"
#include "Game/Vehicle/BirdPathFollower.h"
#include "Game/Vehicle/VehicleAttack.h"
#include "Game/System/BitSet.h"
#include "Game/Vehicle/VehicleModel.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliAttack;
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace Vehicle {
class AirWingCamera;
namespace BirdBase {

class BirdBase;

/* Parameter table passed to Vehicle::BirdBase::BirdBase::BirdBase (23 floats, 0x5C bytes, stored
 * at BirdBase::m_params; struct and field names inferred from BirdBase.cpp). */
struct BirdBaseParams {
    /* 0x00 */ float worldCollisionRadius; /* radius of the sphere that moves through the world */
    /* 0x04 */ float bodyRadius;           /* radius of the sphere of m_vehicleAttack */
    /* 0x08 */ float drag;                 /* linear drag coefficient (IntegrateMotion) */
    /* 0x0C */ float baseAccel;            /* base forward acceleration and max pull cap */
    /* 0x10 */ float boostAccel;           /* boosted forward acceleration */
    /* 0x14 */ float boostRampUpTime;      /* seconds to ramp m_forwardAccel up to boost */
    /* 0x18 */ float boostRampDownTime;    /* seconds to ramp m_forwardAccel down to base */
    /* 0x1C */ float flyPathPullAccel;     /* path-return pull acceleration in STATE_FLY */
    /* 0x20 */ float pitchRate;            /* pitch turn rate (rad/s per input unit) */
    /* 0x24 */ float yawRate;              /* yaw turn rate (rad/s per input unit) */
    /* 0x28 */ float maxPitchDeg;          /* pitch angle clamp in degrees */
    /* 0x2C */ float maxYawDeg;            /* yaw angle clamp in degrees */
    /* 0x30 */ float autoLevelDeg;         /* auto-level angular step in degrees */
    /* 0x34 */ float pathArriveDist;       /* distance threshold to consider near path */
    /* 0x38 */ float maxPathOffset;        /* maximum lateral/radial distance from path */
    /* 0x3C */ float pathAdvanceScale;     /* multiplier on forward displacement along path */
    /* 0x40 */ float attackSpeedDivisor;   /* speed divisor for outgoing ramming damage */
    /* 0x44 */ float maxAttackDamage;      /* cap on outgoing ramming damage */
    /* 0x48 */ float impactSpeedDivisor;   /* speed divisor for self-damage on impact */
    /* 0x4C */ float maxImpactDamage;      /* cap on speed ratio for self-damage */
    /* 0x50 */ float impactDamageScale;    /* scale for the world and for targets that go on */
    /* 0x54 */ float damageCooldown;       /* invincibility/blink duration after damage */
    /* 0x58 */ float pathReturnDelay;      /* idle time before auto-pulling to path (<0 off) */
};
CHECK_SIZEOF(Vehicle::BirdBase::BirdBaseParams, 0x5C);

/* Vehicle::BirdBase::BirdModelBase (class name from RTTI, with no bases): 0x8-byte base class for
 * flying-vehicle model wrappers (e.g. Vehicle::AirWingModel, Vehicle::AirBoltModel). Holds an
 * opaque 0x14-byte Impl via boost::scoped_ptr at 0x4. Method and member names are inferred from
 * BirdModelBase.cpp and VehicleModel (GetFrameMatrix mirrors VehicleModel::GetFrameMatrix). */
class BirdModelBase {
  public:
    struct Impl;

    /* What the model plays (names inferred). An enum: the state takes four bytes here and one byte
     * in the PS2 release (SLUS-21261), where Impl::ChangeState stores it at 0x5B3740. */
    enum State {
        STATE_IDLE = 0,  /* MOTION_IDLE */
        STATE_FLY = 1,   /* MOTION_FLY, _CLIMB or _DIVE, by the climb of the owner's velocity */
        STATE_CLIMB = 2, /* MOTION_CLIMB; no caller sets this state */
        STATE_DAMAGE = 3 /* MOTION_DAMAGE, then STATE_FLY */
    };

    /* The motions: the rows of the descriptors' two motion tables (names inferred from the code
     * that plays them). */
    enum Motion { MOTION_IDLE, MOTION_FLY, MOTION_CLIMB, MOTION_DIVE, MOTION_DAMAGE, MOTION_COUNT };

    /* Allocates the 0x14-byte Impl and stores it in m_impl (null if allocation fails). Impl's
     * constructor allocates a 0x4-byte inner model wrapper (USA (GUPE8P) 0x8022F058), which
     * separately allocates a 0x6C-byte underlying state object (storing null on allocation
     * failure), using owner (retained as a borrowed pointer for the lifetime of this model) and
     * desc. The wrapper's forwarding methods pass that underlying state through without a null
     * check. Methods below that reach the wrapper therefore require m_impl, the wrapper, and its
     * underlying 0x6C-byte state to be non-null; state-only methods (StartBlink, ChangeState)
     * require only m_impl to be non-null. */
    BirdModelBase(BirdBase *owner, const VehicleModelDesc *desc);
    virtual ~BirdModelBase();

    /* Forwards parameters to Impl's inner model wrapper (VehicleModel::SetMaterialParam, which
     * keeps the pointer; requires m_impl, the wrapper, and its underlying 0x6C-byte state to be
     * non-null). */
    void SetMaterialParam(const MaterialParam *parameters);
    /* Stops blinking (clears Impl::FLAG_BLINKING) and shows the model if hidden (requires m_impl
     * to be non-null, and both the wrapper and its underlying 0x6C-byte state to be non-null when
     * Impl::FLAG_HIDDEN is set). */
    void StopBlink();
    /* Starts blinking visibility each update (sets Impl::FLAG_BLINKING; state-only, requires only
     * m_impl to be non-null). */
    void StartBlink();
    /* Queries the current motion frame from Impl's inner model wrapper (requires m_impl, the
     * wrapper, and its underlying 0x6C-byte state to be non-null). */
    float GetMotionFrame();
    /* Returns a borrowed pointer to frame matrix index from Impl's inner model wrapper (requires
     * m_impl, the wrapper, and its underlying 0x6C-byte state to be non-null). The callee at USA
     * (GUPE8P) 0x8022FCE8 computes frames + index * 0x34 + 4 without a range check, so index must
     * address an existing frame in the live frame array; the returned pointer remains valid only
     * while the inner model is alive. */
    Matrix34 *GetFrameMatrix(int index);
    /* Updates Impl's inner model wrapper transform from position and rotation (requires m_impl,
     * the wrapper, and its underlying 0x6C-byte state to be non-null). */
    void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Sets Impl's state to state and resets its substate to 0 (state-only; requires only m_impl to
     * be non-null). */
    void ChangeState(State state);
    /* Advances Impl's blink toggle, state machine and inner model wrapper by dt (requires m_impl,
     * the wrapper, and its underlying 0x6C-byte state to be non-null; STATE_FLY also reads
     * owner->m_velocity). */
    void Update(float dt);

    /* 0x4 */ boost::scoped_ptr<Impl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Vehicle::BirdBase::BirdModelBase, 0x8);

/* Vehicle::BirdBase::BirdBase (class name from RTTI, with CharInfo and Vehicle::TVehicleBase as its
 * bases): 0x120-byte base class for bird/flying vehicles such as AirWing and AirBolt. Layout comes
 * from its constructor (USA (GUPE8P) 0x802CC0E8) and AirWing/AirBolt member accesses. Method,
 * flag, state and member names (except inherited ones) are inferred from BirdBase.cpp. */
class BirdBase : public TVehicleBase {
  public:
    /* What the vehicle does (names inferred). An enum, as for the model: the PS2 release
     * (SLUS-21261) reads one byte in Update (0x5B2878). */
    enum State {
        STATE_IDLE = 0,
        STATE_JOIN_PATH = 1, /* a character has got in: flies to the path */
        STATE_FLY = 2,       /* flies along the path */
        STATE_STOP = 3,      /* the character has left */
        STATE_DESTROYED = 4
    };

    /* Bit indices in m_flags (names inferred from BirdBase.cpp). */
    enum Flag {
        FLAG_WORLD_COLLISION = 0, /* run world collision sweep in Update */
        FLAG_HAS_STEER_INPUT = 1, /* steering input received this frame */
        FLAG_BOOST = 2,           /* boost control held */
        FLAG_CAN_STEER = 3,       /* accept AccelerateInputCommand */
        FLAG_CLAMP_TO_PATH = 4,   /* clamp offset to m_params->maxPathOffset */
        FLAG_PULL_TO_PATH = 5,    /* apply path-return acceleration */
        FLAG_LIMIT_ANGLES = 6,    /* clamp pitch/yaw to maxPitchDeg/maxYawDeg */
        FLAG_AUTO_LEVEL = 7,      /* level orientation toward neutral */
        FLAG_DESTROY_ON_HIT = 8,  /* transition to STATE_DESTROYED on world collision */
        FLAG_NO_INPUT = 9,        /* steering blocked by a SetCollision "NoInput" area */
        FLAG_ON_PATH = 10         /* path-relative flight active */
    };

    BirdBase(Kind::Id kind, const BirdBaseParams *params);
    virtual ~BirdBase();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    virtual void OnCommand(CharCommand *command);
    virtual void OnCollision(CollisionEventArgs &args);
    virtual void Update(float dt);
    virtual void StartDriving(const boost::weak_ptr<CharInfo> &character);
    virtual void StopDriving();
    virtual bool UsesInputWithoutCamera();
    virtual bool ProvidesDriverMotionFrame();
    virtual float GetDriverMotionFrame();
    virtual void SetMaterialParam(const MaterialParam *parameters);

    /* Empty hook called at the start of the AirWing and AirBolt destructors. */
    void Cleanup();
    /* Post-model setup: creates m_attackColli with the OnHitBefore and OnHitAfter callbacks. */
    void SetupAttack();

  private:
    /* Sets FLAG_NO_INPUT while the sphere of m_vehicleAttack touches a SetCollision "NoInput" area
     * (CharInfo::ID_NO_INPUT). */
    void CheckNoInput();
    /* Turns the vehicle from m_steerInput, levels it out (FLAG_AUTO_LEVEL) and limits pitch and
     * yaw (FLAG_LIMIT_ANGLES), relative to the path frame while FLAG_ON_PATH is set. */
    void UpdateRotation(float dt);
    /* Pulls the vehicle back toward the path (FLAG_PULL_TO_PATH). */
    void ApplyPathPull(float dt);
    /* Keeps the vehicle within m_params->maxPathOffset of the path point. */
    void ClampToPath();
    /* Switches to path-relative flight: converts position, velocity and rotation into the path
     * frame and sets FLAG_ON_PATH. */
    void EnterPathFlight();
    /* Attaches to the path at m_position and returns the inverse of the path frame. */
    Matrix34 GetInversePathFrame();
    /* Path-relative flight (FLAG_ON_PATH). At the path's end the driver has to jump off
     * (MakeDriverJump). */
    void UpdatePathFlight(float dt);
    /* Free flight (when FLAG_ON_PATH is clear). */
    void UpdateFreeFlight(float dt);
    /* The damage callback of m_vehicleAttack: passes param.m_damage to ApplyDamage. The result is
     * ATTACK_RESULT_DESTROYED when the health is then 0 or less, otherwise
     * ATTACK_RESULT_DAMAGED. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Computes self-damage from speed into normal scaled by scale and passes it to ApplyDamage. */
    void ApplyImpactDamage(const Vector3 *position, const Vector3 *normal, float scale);
    /* The callback after a hit of the sweep's attack: calls ApplyImpactDamage when the payload has
     * the hit's normal, with the scale impactDamageScale for ATTACK_RESULT_DAMAGED and 1 for any
     * other result. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The callback before a hit of the sweep's attack: computes the ramming damage from the speed
     * and the hit normal. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Takes damage: at 1 or more, once per cooldown (m_params->damageCooldown), loses health,
     * plays SE_WV90_AWVOICE3 and vibrates the controller harder. */
    void ApplyDamage(float damage, const Vector3 *position, const Vector3 *direction);
    /* Goes on to the next substate (m_substate) of the state. Matching workaround: an inferred
     * inline member (name inferred). Update calls UpdateStop (USA (GUPE8P) 0x802CBABC), which uses
     * it, although the compiler expands a function of that size unless it contains a call that
     * could be expanded as well. Revisit when a release with a copy turns up. */
    void NextStep() {
        m_substate++;
    }
    /* The state handlers for STATE_STOP, STATE_FLY and STATE_JOIN_PATH. */
    void UpdateStop(float dt);
    void UpdateFly(float dt);
    void UpdateJoinPath(float dt);

  public:
    /* 0x09C */ BitSet32 m_flags;
    /* 0x0A0 */ BirdModelBase *m_model;
    /* 0x0A4 */ Vector3 m_prevPosition;
    /* 0x0B0 */ Angle3 m_pathRotation;  /* rotation relative to path frame */
    /* 0x0BC */ Vector3 m_pathOffset;   /* position offset in path frame */
    /* 0x0C8 */ Vector3 m_pathVelocity; /* velocity in path frame */
    /* 0x0D4 */ Vector3 m_pathAccel;    /* acceleration in path frame */
    /* 0x0E0 */ Vector3 m_steerInput;   /* steering input of this frame */
    /* 0x0EC */ float m_forwardAccel;   /* forward acceleration */
    /* 0x0F0 */ float m_pathPullAccel;  /* current path-return pull acceleration */
    /* 0x0F4 */ const BirdBaseParams *m_params;
    /* The step within m_state. */
    /* 0x0F8 */ int m_substate;
    /* 0x0FC */ State m_state;
    /* 0x100 */ AirWingCamera *m_camera;
    /* 0x104 */ BirdPathFollower m_pathFollower;
    /* 0x108 */ Attack m_vehicleAttack;
    /* 0x10C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attackColli;
    /* 0x114 */ BitSet32 m_sweepFlags;   /* SweepFlag bits */
    /* 0x118 */ float m_damageCooldown;  /* remaining damage cooldown and blink timer */
    /* 0x11C */ float m_pathReturnTimer; /* idle time toward m_params->pathReturnDelay */
};
CHECK_SIZEOF_GC(Vehicle::BirdBase::BirdBase, 0x120);

} // namespace BirdBase
} // namespace Vehicle

#endif
