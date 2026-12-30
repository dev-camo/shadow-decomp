#ifndef GAME_EGGMECACTRLUNIT_H
#define GAME_EGGMECACTRLUNIT_H

#include "Game/BossCtrlUnit.h"
#include "Game/Callback.h"
#include "Game/EggMecaVarParam.h"
#include "Game/MotionCallbackContainer.h"
#include <dolphin/types.h>
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

struct RpClump;
struct RwFrame;
class MotionBinding;
struct MaterialParam;
struct _stMtnCallbackParam;

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* The control units of the Egg Mecha bosses (class names and bases from RTTI; see BossCtrlUnit.h).
 * The constructors pass their parameter to every base and keep it at 0x8 as well. EggMecaCtrlUnit
 * leaves BossCtrlUnit::Update pure; every unit below overrides it. The overrides of the units with
 * a second Boss base call that base's Update. Non-virtual helper, member and enum names are
 * inferred from their bodies and callers. Regions marked as unknown are set up by the constructors
 * and not mapped yet. */
class EggMecaCtrlUnit : public virtual BossCtrlUnit {
  public:
    /* Motion node indices on the Egg Mecha skeleton (names inferred from the units that follow or
     * rotate each node). Defined as static const ints so ternary expressions (UpdateOrigin) keep
     * branchless MWCC codegen. */
    static const int NODE_UPPER_BODY = 10;
    static const int NODE_IRON_BALL = 24;
    static const int NODE_COCKPIT = 30;
    static const int NODE_LASER1 = 31;
    static const int NODE_LASER0 = 32;

    //! @bug The virtual base is given m_eggMecaParam before it is set. The read never happens:
    //! EggMecaCtrlUnit is abstract, so the most derived unit always constructs BossCtrlUnit itself.
#ifdef SHADOW_MATCHING
    EggMecaCtrlUnit(EggMecaVarParam *param) : BossCtrlUnit(m_eggMecaParam), m_eggMecaParam(param) {}
#else
    EggMecaCtrlUnit(EggMecaVarParam *param) : BossCtrlUnit(param), m_eggMecaParam(param) {}
#endif
    virtual ~EggMecaCtrlUnit() {}

    /* 0x08 */ EggMecaVarParam *m_eggMecaParam;
};
CHECK_SIZEOF(EggMecaCtrlUnit, 0x1C);

/* The constructor binds the two callbacks below to the attack objects of the boss's first two
 * collision probes. */
class EggMecaCtrlUnit_AttackCallback : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_AttackCallback(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_AttackCallback();
    virtual bool Update(float arg);
    /* The first probe's damage callback: the boss takes a hit (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The callback before a hit of the second probe's attack: the boss hits with its body (name
     * inferred). */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(EggMecaCtrlUnit_AttackCallback, 0x1C);

class EggMecaCtrlUnit_GetStatus : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_GetStatus(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_GetStatus();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(EggMecaCtrlUnit_GetStatus, 0x1C);

/* The constructors of this unit and of EggMecaCtrlUnit_CheckMotionAttribute are inline: every Egg
 * Mecha boss unit emits its own copies, and the linker keeps those of the EGG_MECA_0511 unit
 * (0x802E9CB4 and 0x802E9C08), which lie in that unit's code between Init and the descriptor's
 * empty hook. */
class EggMecaModeCtrlUnit : public EggMecaCtrlUnit, public BossModeCtrlUnit {
  public:
    /* Mode numbers stored in BossVarParam::m_mode and m_nextMode (names inferred from the
     * EggMecaModeCtrlUnit_* RTTI class names). Mode 7 has no unit of its own. */
    enum Mode {
        MODE_NONE = 0,
        MODE_EDIT = 1,
        MODE_WAIT = 2,
        MODE_GET_COMBO = 3,
        MODE_GET_ATK = 4,
        MODE_MOVE = 5,
        MODE_DASH = 6,
        MODE_ATK_HAMMER = 8,
        MODE_ATK_SHOOT = 9,
        MODE_ATK_MOVE = 10,
        MODE_ATK_BOMB = 11,
        MODE_ATK_LASER = 12,
        MODE_ATK_JUMP = 13,
        MODE_START = 14,
        MODE_BELOW_HALF = 15,
        MODE_DEATH = 16
    };

    /* Boss-relative motion offsets added to BossVarParam::m_motionIdBase (names inferred from the
     * mode units that play each motion). */
    enum Motion {
        MOTION_HAMMER = 1,
        MOTION_HAMMER_END = 2,
        MOTION_LASER_START = 3,
        MOTION_LASER = 4,
        MOTION_DAMAGE = 5,
        MOTION_DEATH = 6,
        MOTION_JUMP_START = 7,
        MOTION_JUMP = 8,
        MOTION_LANDING = 9,
        MOTION_SHOOT_START = 10,
        MOTION_SHOOT = 11,
        MOTION_SHOOT_END = 12,
        MOTION_WAIT = 13,
        MOTION_START = 14,
        MOTION_MOVE = 15,
        MOTION_ATK_MOVE = 18,
        MOTION_DASH = 19,
        MOTION_BELOW_HALF = 20
    };

    EggMecaModeCtrlUnit(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param), BossModeCtrlUnit(param) {}
    virtual ~EggMecaModeCtrlUnit();
    virtual bool Update(float arg);
    virtual BossCtrlUnit *CreateUnit(int mode);
};
CHECK_SIZEOF(EggMecaModeCtrlUnit, 0x28);

class EggMecaCtrlUnit_Move : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_Move(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_Move();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(EggMecaCtrlUnit_Move, 0x1C);

class EggMecaCtrlUnit_CheckMotionAttribute : public EggMecaCtrlUnit,
                                             public BossCtrlUnit_CheckMotionAttribute {
  public:
    EggMecaCtrlUnit_CheckMotionAttribute(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param), BossCtrlUnit_CheckMotionAttribute(param) {}
    /* The destructor and Update are inline: the copies kept are the ones this class's file emits
     * with its vtable, after its other functions (0x802A71B4 and 0x802A7190). */
    virtual ~EggMecaCtrlUnit_CheckMotionAttribute() {}
    virtual bool Update(float arg) {
        return BossCtrlUnit_CheckMotionAttribute::Update(arg);
    }
    /* Stores the payload of MOTION_EVENT_ATTRIBUTE at EggMecaVarParam::m_motionAttribute. */
    virtual void OnMotionEvent(u16 id, void *payload);
};
CHECK_SIZEOF(EggMecaCtrlUnit_CheckMotionAttribute, 0x24);

class EggMecaCtrlUnit_FixLookCharCamera : public EggMecaCtrlUnit,
                                          public BossCtrlUnit_FixLookCharCamera {
  public:
    EggMecaCtrlUnit_FixLookCharCamera(EggMecaVarParam *param);
    /* Inline, like those of EggMecaCtrlUnit_CheckMotionAttribute (0x802A7280 and 0x802A725C). */
    virtual ~EggMecaCtrlUnit_FixLookCharCamera() {}
    virtual bool Update(float arg) {
        return BossCtrlUnit_FixLookCharCamera::Update(arg);
    }
    virtual bool UpdateCondition();
};
CHECK_SIZEOF(EggMecaCtrlUnit_FixLookCharCamera, 0x4C);

/* The canopy and Eggman displays: a copy of the clump that the resource manager has under key
 * RESOURCE_BOSS and resourceIndex, kept at the matrix of NODE_COCKPIT (30) of the boss (behaviour
 * from the bodies; the parameter name is inferred). */
class EggMecaCtrlUnit_DispCanopy : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_DispCanopy(EggMecaVarParam *param, int resourceIndex);
    virtual ~EggMecaCtrlUnit_DispCanopy();
    virtual bool Update(float arg);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ RwFrame *m_frame;
};
CHECK_SIZEOF(EggMecaCtrlUnit_DispCanopy, 0x24);

class EggMecaCtrlUnit_DispEggman : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_DispEggman(EggMecaVarParam *param, int resourceIndex);
    virtual ~EggMecaCtrlUnit_DispEggman();
    virtual bool Update(float arg);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ RwFrame *m_frame;
};
CHECK_SIZEOF(EggMecaCtrlUnit_DispEggman, 0x24);

/* The eye effect (EGG_MECA_EFFECT_EGGEYE), placed on each update of NODE_COCKPIT (30) by
 * OnMotionNode, which the constructor registers with the boss's motion through m_callback. */
class EggMecaCtrlUnit_DispEye : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_DispEye(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_DispEye();
    virtual bool Update(float arg);
    /* The motion node callback (name inferred). */
    void OnMotionNode(_stMtnCallbackParam &param);

    /* 0x0C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* In USA (GUPE8P), the constructor (0x802A52F8, 0x802A5394) and destructor (0x802A4F38) call
     * the callback's constructor (0x80241858), assignment (0x802416D0) and destructor (0x802414D4)
     * directly on this member. */
    /* 0x14 */ CallbackSlot<void, _stMtnCallbackParam &> m_callback;
};
CHECK_SIZEOF(EggMecaCtrlUnit_DispEye, 0x30);

/* The iron ball (behaviour from the bodies; member, enum and helper names inferred).
 * EggMecaVarParam::m_requestedIronBallState requests a state for m_ironBallState: STATE_HOLD keeps
 * the ball at NODE_IRON_BALL (24) and fades it in over m_params.ironBallFadeTime, STATE_THROW
 * throws it (CalcThrowVelocity gives the launch velocity) and STATE_VANISH fades it out after it
 * lands. The ball's position is m_ironBallPosition; every update sweeps a sphere from the previous
 * position to it and attacks what it hits. */
class EggMecaCtrlUnit_IronBall : public EggMecaCtrlUnit {
  public:
    enum State { STATE_NONE = -1, STATE_HOLD = 0, STATE_THROW = 1, STATE_VANISH = 2 };

    EggMecaCtrlUnit_IronBall(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_IronBall();
    virtual bool Update(float arg);
    /* The two attack callbacks (names inferred). */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    bool CalcThrowVelocity(const Vector3 *start, const Vector3 *target, Vector3 *velocity,
                           float apex, float gravity);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ RwFrame *m_frame;
    /* The iron ball's aura model (stage 411 only, shown while m_auraVisible is set). */
    /* 0x14 */ RpClump *m_auraClump;
    /* 0x18 */ RwFrame *m_auraFrame;
    /* 0x1C */ Vector3 m_previousPosition;
    /* 0x28 */ Vector3 m_velocity;
    /* 0x34 */ Vector3 m_acceleration;
    /* 0x40 */ float m_time;
    /* 0x44 */ boost::weak_ptr<Effect::System::EffectElement> m_effect0;
    /* 0x4C */ boost::weak_ptr<Effect::System::EffectElement> m_effect1;
    /* 0x54 */ MaterialParam *m_materialParam;
    /* 0x58 */ MaterialParam *m_auraMaterialParam;
    /* 0x5C */ u8 field_0x5C[0x60 - 0x5C]; /* unknown */
    /* 0x60 */ u8 m_started;
    /* 0x61 */ u8 m_auraClumpVisible; /* the last EggMecaVarParam::m_auraVisible */
};
CHECK_SIZEOF(EggMecaCtrlUnit_IronBall, 0x74);

/* One of the two eye lasers (behaviour from the bodies; member, enum and helper names inferred).
 * EggMecaVarParam::m_requestedLaserStates[m_index] requests a state for m_laserStates[m_index]:
 * STATE_CHARGE charges for m_params.laserChargeTime, STATE_FIRE fires for m_params.laserFireTime
 * while sweeping the beam over m_sweep, STATE_OFF is off. The beam starts at NODE_LASER0 (index 0)
 * or NODE_LASER1 of the boss, is aimed 5 units below m_targetPosition and is cut at the first wall
 * it meets. */
class EggMecaCtrlUnit_Laser : public EggMecaCtrlUnit {
  public:
    enum State { STATE_NONE = -1, STATE_OFF = 0, STATE_CHARGE = 1, STATE_FIRE = 2 };

    EggMecaCtrlUnit_Laser(EggMecaVarParam *param, int index);
    virtual ~EggMecaCtrlUnit_Laser();
    virtual bool Update(float arg);
    /* The two attack callbacks (names inferred). */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void UpdateBeamEffect();
    void UpdateBeam(bool attack);
    /* Moves the hit effect to the end of the beam (behaviour from its body). UpdateBeam passes
     * whether the beam existed before this update; the function does not use it (type inferred). */
    void UpdateHitEffect(boost::shared_ptr<Effect::System::EffectElement> effect, bool started);
    Angle3 GetBeamRotation();
    void AimAtTarget();
    void UpdateOrigin();
    void StopEffects();

    /* 0x0C */ float m_pitch;
    /* 0x10 */ float m_yaw;
    /* 0x14 */ float m_roll;
    /* 0x18 */ float m_sweepAngle;
    /* 0x1C */ float m_sweep;
    /* 0x20 */ Vector3 m_origin;
    /* 0x2C */ Vector3 m_end;
    /* 0x38 */ Vector3 m_previousEnd;
    /* 0x44 */ u8 field_0x44[0x5C - 0x44]; /* unknown */
    /* 0x5C */ float m_chargeTime;
    /* 0x60 */ float m_fireTime;
    /* 0x64 */ u8 m_started;
    /* 0x68 */ boost::weak_ptr<Effect::System::EffectElement> m_beamEffect;
    /* 0x70 */ boost::weak_ptr<Effect::System::EffectElement> m_hitEffect;
    /* 0x78 */ s32 m_index; /* the constructor's index */
    /* 0x7C */ float m_length;
    /* 0x80 */ float m_width;
};
CHECK_SIZEOF(EggMecaCtrlUnit_Laser, 0x94);

/* A bomb that circles center (behaviour from the bodies; member, enum and helper names inferred).
 * It grows for m_params.bombGrowTime (STATE_GROW), then moves outwards from
 * m_params.bombStartDistance under m_params.bombAcceleration and m_params.bombDrag while turning
 * at m_angularSpeed (STATE_MOVE) until it is farther than m_params.bombEndDistance (STATE_END,
 * which ends the unit). Every update before that sweeps a sphere of radius m_params.bombRadius
 * along its path and attacks what it hits. */
class EggMecaCtrlUnit_Bomb : public EggMecaCtrlUnit {
  public:
    enum State { STATE_NONE = -1, STATE_GROW = 0, STATE_MOVE = 1, STATE_END = 2 };

    /* center is passed by value: EggMecaModeCtrlUnit_ATK_BOMB's constructor copies the boss
     * position into a stack temporary (Vector3's copy constructor) and passes its address. */
    EggMecaCtrlUnit_Bomb(EggMecaVarParam *param, Vector3 center, float angle, float angularSpeed);
    virtual ~EggMecaCtrlUnit_Bomb();
    virtual bool Update(float arg);
    /* The two attack callbacks (names inferred). */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void UpdatePosition();
    void IntegrateDistance(float &position, float &velocity, const float &acceleration, float drag,
                           float duration);

    /* 0x0C */ Vector3 m_center;
    /* 0x18 */ Vector3 m_previousPosition;
    /* 0x24 */ Vector3 m_position;
    /* 0x30 */ float m_distance;
    /* 0x34 */ float m_velocity;
    /* 0x38 */ float m_angle;
    /* 0x3C */ float m_angularSpeed;
    /* 0x40 */ float m_time;
    /* 0x44 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x4C */ s32 m_state;
    /* 0x50 */ s32 m_request;
};
CHECK_SIZEOF(EggMecaCtrlUnit_Bomb, 0x64);

/* A shock wave on the ground below EggMecaVarParam::m_ironBallPosition (behaviour from the bodies;
 * member and helper names inferred). The constructor starts effect effectIndex there, shakes the
 * camera, vibrates the pad and creates an attacking probe of radius m_params.ironBallRadius. Update
 * grows the probe over m_params.shockWaveTime to m_params.shockWaveRadius (half that for
 * EGG_MECA_EFFECT_EGGSHOCKWAVE_B, the one the iron ball starts when it lands), keeping it on a cone
 * 0.45 pi below m_position, and reports true once the time is up. */
class EggMecaCtrlUnit_ShockWave : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_ShockWave(EggMecaVarParam *param, int effectIndex);
    virtual ~EggMecaCtrlUnit_ShockWave();
    virtual bool Update(float arg);
    /* The attack's callback before a hit; it does nothing (name inferred). */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x0C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* 0x14 */ float m_time;
    /* 0x18 */ int m_effectIndex;
    /* 0x1C */ Vector3 m_position;
    /* 0x28 */ bool m_half;
};
CHECK_SIZEOF(EggMecaCtrlUnit_ShockWave, 0x3C);

/* Turns the upper body (behaviour from the bodies; member and helper names inferred). Update only
 * keeps the frame time; the motion callback of NODE_UPPER_BODY (10) turns the node by m_angle,
 * driven by m_params.rollAcceleration and m_params.rollDrag while EggMecaVarParam::m_rollingUpper
 * is set, then slowed by the drag alone while m_angularVelocity is above m_params.minRollSpeed,
 * then stepped back to 0. EGG_MECA_EFFECT_EGGLIGHT follows the node. */
class EggMecaCtrlUnit_RollUpper : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_RollUpper(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_RollUpper();
    virtual bool Update(float arg);
    void OnMotionNode(_stMtnCallbackParam &param);
    void IntegrateAngle(float &angle, float &velocity, const float &acceleration, float drag,
                        float duration);
    float StepAngle(float target, float current, float step);

    /* 0x0C */ float m_duration;
    /* 0x10 */ float m_angle;
    /* 0x14 */ float m_angularVelocity;
    /* 0x18 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* In USA (GUPE8P), the constructor (0x802A103C, 0x802A10E4) and destructor (0x802A0C7C) call
     * the callback's constructor (0x80241858), assignment (0x802416D0) and destructor (0x802414D4)
     * directly on this member. */
    /* 0x20 */ CallbackSlot<void, _stMtnCallbackParam &> m_callback;
};
CHECK_SIZEOF(EggMecaCtrlUnit_RollUpper, 0x3C);

/* The aura model (resource 7 of group 0x16, registered as "Aura"), shown while
 * EggMecaVarParam::m_auraVisible is set (behaviour from the bodies; member names inferred). */
class EggMecaCtrlUnit_DispAura : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_DispAura(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_DispAura();
    virtual bool Update(float arg);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ MotionBinding *m_motionBinding;
    /* 0x14 */ MaterialParam *m_materialParam;
    /* 0x18 */ u8 m_visible; /* a copy of EggMecaVarParam::m_auraVisible */
};
CHECK_SIZEOF(EggMecaCtrlUnit_DispAura, 0x2C);

/* Only the destructor, the empty Update and the vtable of this unit are in the executable; nothing
 * constructs it. */
class EggMecaCtrlUnit_DispGuideCircle : public EggMecaCtrlUnit {
  public:
    virtual ~EggMecaCtrlUnit_DispGuideCircle();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(EggMecaCtrlUnit_DispGuideCircle, 0x1C);

/* Keeps the boss inside the stage's area (behaviour from the body): within the square of half
 * side m_params.areaHalfWidth at stage 310, within the circle of radius m_params.areaRadius at
 * stage 411, and at stage 511, while its health ratio is below one half and it is not in
 * MODE_BELOW_HALF, between the radii m_params.areaInnerRadius and m_params.areaOuterRadius. */
class EggMecaCtrlUnit_AdjustCircleArea : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_AdjustCircleArea(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_AdjustCircleArea();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(EggMecaCtrlUnit_AdjustCircleArea, 0x1C);

#endif
