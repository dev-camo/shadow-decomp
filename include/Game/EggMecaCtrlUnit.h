#ifndef GAME_EGGMECACTRLUNIT_H
#define GAME_EGGMECACTRLUNIT_H

#include "Game/BossCtrlUnit.h"
#include "Game/EggMecaVarParam.h"
#include "Game/UnkMotionCallback_802414D4.h"
#include <dolphin/types.h>
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

struct RpClump;
struct RwFrame;
class Unk80015A7C;
struct Unk801A35ACParameters;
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
 * a second Boss base call that base's Update. Regions marked as unknown are set up by the
 * constructors and not mapped yet. */
class EggMecaCtrlUnit : public virtual BossCtrlUnit {
  public:
    //! @bug The virtual base is given m_eggMecaParam before it is set. The read never happens:
    //! EggMecaCtrlUnit is abstract, so the most derived unit always constructs BossCtrlUnit itself.
    EggMecaCtrlUnit(EggMecaVarParam *param)
        : BossCtrlUnit(m_eggMecaParam), m_eggMecaParam(param) {}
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
    /* The first probe's second callback: the boss takes a hit (name after its address). */
    void fn_802A6388(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The second probe's first callback (name after its address). */
    void fn_802A634C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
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
    /* Stores the payload of event 0x5000 at EggMecaVarParam::field_0x21C. */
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
    virtual bool fn_80291514();
};
CHECK_SIZEOF(EggMecaCtrlUnit_FixLookCharCamera, 0x4C);

/* The canopy and Eggman displays: a copy of the clump that the resource manager has under key
 * 0x16 and resourceIndex, kept at the matrix of motion node 30 of the boss (behaviour from the
 * bodies; the parameter name is inferred). */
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

/* The eye effect (effect 0x1A), placed on each update of motion node 30 by fn_802A4D44, which the
 * constructor registers with the boss's motion through m_callback. */
class EggMecaCtrlUnit_DispEye : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_DispEye(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_DispEye();
    virtual bool Update(float arg);
    /* The motion node callback (name after its address). */
    void fn_802A4D44(_stMtnCallbackParam &param);

    /* 0x0C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* In USA (GUPE8P), the constructor (0x802A52F8, 0x802A5394) and destructor (0x802A4F38) call
     * UnkMotionCallback_802414D4's constructor (0x80241858), assignment (0x802416D0) and
     * destructor (0x802414D4) directly on this member. */
    /* 0x14 */ UnkMotionCallback_802414D4 m_callback;
};
CHECK_SIZEOF(EggMecaCtrlUnit_DispEye, 0x30);

/* The iron ball (behaviour from the bodies; member names inferred). EggMecaVarParam::field_0x220
 * requests a state for EggMecaVarParam::field_0x224: 0 holds the ball at motion node 24 of the
 * boss and grows it over m_params.field_0x7C, 1 throws it (fn_802A3490 gives the launch velocity)
 * and 2 shrinks it after it lands. The ball's position is EggMecaVarParam::field_0x228; every
 * update sweeps a sphere from the previous position to it and attacks what it hits. */
class EggMecaCtrlUnit_IronBall : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_IronBall(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_IronBall();
    virtual bool Update(float arg);
    /* The two attack callbacks (names after their addresses). */
    void fn_802A35DC(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802A35D8(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    bool fn_802A3490(const Vector3 *start, const Vector3 *target, Vector3 *velocity, float apex,
                     float gravity);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ RwFrame *m_frame;
    /* A second ball model, only on stage 411. */
    /* 0x14 */ RpClump *m_stageClump;
    /* 0x18 */ RwFrame *m_stageFrame;
    /* 0x1C */ Vector3 m_previousPosition;
    /* 0x28 */ Vector3 m_velocity;
    /* 0x34 */ Vector3 m_acceleration;
    /* 0x40 */ float m_time;
    /* 0x44 */ boost::weak_ptr<Effect::System::EffectElement> m_effect0;
    /* 0x4C */ boost::weak_ptr<Effect::System::EffectElement> m_effect1;
    /* 0x54 */ Unk801A35ACParameters *m_parameters;
    /* 0x58 */ Unk801A35ACParameters *m_stageParameters;
    /* 0x5C */ u8 field_0x5C[0x60 - 0x5C]; /* unknown */
    /* 0x60 */ u8 m_started;
    /* 0x61 */ u8 field_0x61; /* the last EggMecaVarParam::field_0x24A */
};
CHECK_SIZEOF(EggMecaCtrlUnit_IronBall, 0x74);

/* One of the two eye lasers (behaviour from the bodies; member and helper names inferred).
 * EggMecaVarParam::field_0x234[m_index] requests a state for field_0x23C[m_index]: 1 charges for
 * m_params.field_0x84, 2 fires for m_params.field_0x88 while sweeping the beam over m_sweep, 0 is
 * off. The beam starts at motion node 32 (index 0) or 31 of the boss, is aimed 5 units below
 * EggMecaVarParam::field_0x1CC and is cut at the first wall it meets. */
class EggMecaCtrlUnit_Laser : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_Laser(EggMecaVarParam *param, int index);
    virtual ~EggMecaCtrlUnit_Laser();
    virtual bool Update(float arg);
    /* The two attack callbacks (names after their addresses). */
    void fn_802A2114(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802A2110(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802A2438();
    void fn_802A2830(bool attack);
    /* Moves the hit effect to the end of the beam (behaviour from its body). fn_802A2830 passes
     * whether the beam existed before this update; the function does not use it (type inferred). */
    void fn_802A3018(boost::shared_ptr<Effect::System::EffectElement> effect, bool started);
    UnkRotation3 fn_802A3070();
    void fn_802A30B4();
    void fn_802A31A4();
    void fn_802A3210();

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

/* A bomb that circles center (behaviour from the bodies; member and helper names inferred). It
 * grows for m_params.field_0xC0 (state 0), then moves outwards from m_params.field_0xC4 under
 * the acceleration m_params.field_0xD4 and drag m_params.field_0xD8 while turning at m_speed
 * (state 1) until it is farther than m_params.field_0xC8 (state 2, which ends the unit). Every
 * update before that sweeps a sphere of radius m_params.field_0xE4 along its path and attacks
 * what it hits. */
class EggMecaCtrlUnit_Bomb : public EggMecaCtrlUnit {
  public:
    /* center is passed by value: EggMecaModeCtrlUnit_ATK_BOMB's constructor copies the boss
     * position into a stack temporary (Vector3's copy constructor) and passes its address. */
    EggMecaCtrlUnit_Bomb(EggMecaVarParam *param, Vector3 center, float angle, float speed);
    virtual ~EggMecaCtrlUnit_Bomb();
    virtual bool Update(float arg);
    /* The two attack callbacks (names after their addresses). */
    void fn_802A1380(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802A137C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802A13E4();
    void fn_802A1288(float *position, float *velocity, const float *acceleration, float drag,
                     float duration);

    /* 0x0C */ Vector3 m_center;
    /* 0x18 */ Vector3 m_previousPosition;
    /* 0x24 */ Vector3 m_position;
    /* 0x30 */ float m_distance;
    /* 0x34 */ float m_velocity;
    /* 0x38 */ float m_angle;
    /* 0x3C */ float m_speed;
    /* 0x40 */ float m_time;
    /* 0x44 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x4C */ s32 m_state;
    /* 0x50 */ s32 m_request;
};
CHECK_SIZEOF(EggMecaCtrlUnit_Bomb, 0x64);

/* A shock wave on the ground below EggMecaVarParam::field_0x228 (behaviour from the bodies;
 * member and helper names inferred). The constructor starts effect effectIndex there, shakes the
 * camera, vibrates the pad and creates an attacking probe of radius m_params.field_0x5C. Update
 * grows the probe over m_params.field_0x6C to m_params.field_0x64 (half that for effect 7, the
 * one the iron ball starts when it lands), keeping it on a cone 0.45 pi below m_position, and
 * reports true once the time is up. */
class EggMecaCtrlUnit_ShockWave : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_ShockWave(EggMecaVarParam *param, int effectIndex);
    virtual ~EggMecaCtrlUnit_ShockWave();
    virtual bool Update(float arg);
    /* The probe's attack callback; it does nothing. */
    void fn_8029FDCC(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x0C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* 0x14 */ float m_time;
    /* 0x18 */ int m_effectIndex;
    /* 0x1C */ Vector3 m_position;
    /* 0x28 */ bool m_half;
};
CHECK_SIZEOF(EggMecaCtrlUnit_ShockWave, 0x3C);

/* Turns the upper body (behaviour from the bodies; member and helper names inferred). Update
 * only keeps the frame time; the motion callback of node 10 turns the node by m_angle, driven by
 * the acceleration m_params.field_0xB4 and drag m_params.field_0xB8 while
 * EggMecaVarParam::field_0x249 is set, then slowed by the drag alone while m_angularVelocity is
 * above m_params.field_0xBC, then stepped back to 0. Effect 0x1B follows the node. */
class EggMecaCtrlUnit_RollUpper : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_RollUpper(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_RollUpper();
    virtual bool Update(float arg);
    void fn_802A09D0(_stMtnCallbackParam &param);
    void fn_802A08A0(float *angle, float *velocity, const float *acceleration, float drag,
                     float duration);
    float fn_802A0828(float target, float current, float step);

    /* 0x0C */ float m_duration;
    /* 0x10 */ float m_angle;
    /* 0x14 */ float m_angularVelocity;
    /* 0x18 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* In USA (GUPE8P), the constructor (0x802A103C, 0x802A10E4) and destructor (0x802A0C7C) call
     * UnkMotionCallback_802414D4's constructor (0x80241858), assignment (0x802416D0) and
     * destructor (0x802414D4) directly on this member. */
    /* 0x20 */ UnkMotionCallback_802414D4 m_callback;
};
CHECK_SIZEOF(EggMecaCtrlUnit_RollUpper, 0x3C);

/* The aura model (resource 7 of group 0x16, registered as "Aura"), shown while
 * EggMecaVarParam::field_0x24A is set (behaviour from the bodies; member names inferred). */
class EggMecaCtrlUnit_DispAura : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_DispAura(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_DispAura();
    virtual bool Update(float arg);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ Unk80015A7C *m_motion;
    /* 0x14 */ Unk801A35ACParameters *m_parameters;
    /* 0x18 */ u8 m_visible; /* a copy of EggMecaVarParam::field_0x24A */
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
 * side m_params.field_0xE8 at stage 310, within the circle of radius m_params.field_0xEC at stage
 * 411, and at stage 511, while its health ratio is below one half and it is not in state 15,
 * between the radii m_params.field_0xF0 and m_params.field_0xF4. */
class EggMecaCtrlUnit_AdjustCircleArea : public EggMecaCtrlUnit {
  public:
    EggMecaCtrlUnit_AdjustCircleArea(EggMecaVarParam *param);
    virtual ~EggMecaCtrlUnit_AdjustCircleArea();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(EggMecaCtrlUnit_AdjustCircleArea, 0x1C);

#endif
