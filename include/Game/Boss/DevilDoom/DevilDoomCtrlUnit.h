#ifndef GAME_BOSS_DEVILDOOM_DEVILDOOMCTRLUNIT_H
#define GAME_BOSS_DEVILDOOM_DEVILDOOMCTRLUNIT_H

#include "Game/Boss/AttackCallbackContainer.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/System/Callback.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Boss/DevilDoom/DevilDoomVarParam.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Boss/MotionCallbackContainer.h"
#include "Game/Common/Target.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpClump;
struct _stMtnPlayWork;
struct MotionTransform;
struct _stMtnCallbackParam;
class MotionBinding;
class GiHPGaugeEnemy;
class CharCommand;
struct RwFrame;
struct MaterialParam;

/* The control units of the DEVIL_DOOM boss (class names and bases from RTTI; see BossCtrlUnit.h).
 * Most are defined at 0x803060C4-0x8030BCD4 (USA); DevilDoomCtrlUnit_PsychoObjectControl,
 * DevilDoomCtrlUnit_BitGroupControl and DevilDoomCtrlUnit_BitAttackControl are defined later in
 * the code, with the boss's psycho object and bit units. The constructors marked inline are those
 * whose copies the linker keeps from the DEVIL_DOOM unit. Only the classes that the boss task and
 * its mode units create, and their bases, are declared. Each declares its destructor and, where its
 * vtable shows an override, Update; DevilDoomCtrlUnit_CheckMotionAttribute also declares its
 * override of OnMotionEvent, and the four classes derived from DevilDoomCtrlUnit_AttackCallback
 * declare their overrides of AttackCallbackContainer::OnDamage. Other overrides and further
 * virtual functions are not declared yet. The parameter types are inferred from the callers, which
 * pass their DevilDoomVarParam, and the parameter names (index, motionId, position, direction)
 * are inferred. Regions marked unknown are set up by the out-of-line constructors and not mapped
 * yet. */

/* Turns matrix towards target, at most maxAngle away from its z axis (defined in
 * DevilDoomCtrlUnit.cpp; name inferred). */
void TurnMatrixTowards(Matrix34 *matrix, const Vector3 *target, float maxAngle);

/* The base of the boss's units. The constructor and the destructor are inline, as in the base units
 * of the other bosses: their copies (0x80306554 and 0x8030631C) follow the constructor and the
 * destructor of DevilDoomCtrlUnit_DoomsEye, the first functions that call them, and the North
 * American Xbox release expands the constructor in the unit of DevilDoom.cpp (0x116AA0 and
 * 0x116D70). */
class DevilDoomCtrlUnit : public virtual BossCtrlUnit {
  public:
    //! @bug The virtual base is given m_devilDoomParam before it is set. The read never happens:
    //! DevilDoomCtrlUnit is abstract, so the most derived unit always constructs BossCtrlUnit
    //! itself.
#ifdef SHADOW_MATCHING
    DevilDoomCtrlUnit(DevilDoomVarParam *param)
        : BossCtrlUnit(m_devilDoomParam), m_devilDoomParam(param) {}
#else
    DevilDoomCtrlUnit(DevilDoomVarParam *param) : BossCtrlUnit(param), m_devilDoomParam(param) {}
#endif
    virtual ~DevilDoomCtrlUnit() {}

    /* 0x08 */ DevilDoomVarParam *m_devilDoomParam;
};
CHECK_SIZEOF(DevilDoomCtrlUnit, 0x1C);

/* The constructor is inline: the boss task's copy (0x8030C27C) is the one the linker keeps. Its
 * vtable (0x8055B84C-0x8055B884, USA) points to the destructor, Update and CreateUnit declared
 * below; its other function entries are adjustment thunks. The words after the vtable are
 * CreateUnit's switch table. */
class DevilDoomModeCtrlUnit : public DevilDoomCtrlUnit, public BossModeCtrlUnit {
  public:
    /* Mode numbers stored in BossVarParam::m_mode and m_nextMode (names inferred from the
     * DevilDoomModeCtrlUnit_* RTTI class names). */
    enum Mode {
        MODE_NONE = 0,
        MODE_EDIT = 1,
        MODE_WAIT = 2,
        MODE_GET_ATK = 3,
        MODE_INVERSE = 4,
        MODE_CHAOS_CONTROL = 5,
        MODE_ATK_FIRE = 6,
        MODE_ATK_PSYCHO_PREPARE = 7,
        MODE_ATK_PSYCHO_THROW = 8,
        MODE_ATK_BIT1 = 9,
        MODE_ATK_BIT2 = 10,
        MODE_ATK_BIT3 = 11,
        MODE_START = 12,
        MODE_BELOW_HALF = 13,
        MODE_DEATH = 14
    };

    DevilDoomModeCtrlUnit(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param), BossModeCtrlUnit(param) {}
    virtual ~DevilDoomModeCtrlUnit();
    virtual bool Update(float arg);
    virtual BossCtrlUnit *CreateUnit(int mode);
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit, 0x28);

/* Constructor at 0x8030AB70. */
class DevilDoomCtrlUnit_AttackCallback : public DevilDoomCtrlUnit, public AttackCallbackContainer {
  public:
    DevilDoomCtrlUnit_AttackCallback(DevilDoomVarParam *param, int index);
    virtual bool Update(float arg) {
        return false;
    }
};
CHECK_SIZEOF(DevilDoomCtrlUnit_AttackCallback, 0x20);

class DevilDoomCtrlUnit_AttackCallbackChest : public DevilDoomCtrlUnit_AttackCallback {
  public:
    DevilDoomCtrlUnit_AttackCallbackChest(DevilDoomVarParam *param, int index)
        : BossCtrlUnit(param), DevilDoomCtrlUnit_AttackCallback(param, index) {}
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(DevilDoomCtrlUnit_AttackCallbackChest, 0x20);

class DevilDoomCtrlUnit_AttackCallbackEye : public DevilDoomCtrlUnit_AttackCallback {
  public:
    DevilDoomCtrlUnit_AttackCallbackEye(DevilDoomVarParam *param, int index)
        : BossCtrlUnit(param), DevilDoomCtrlUnit_AttackCallback(param, index) {}
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(DevilDoomCtrlUnit_AttackCallbackEye, 0x20);

class DevilDoomCtrlUnit_AttackCallbackEyeL : public DevilDoomCtrlUnit_AttackCallbackEye {
  public:
    DevilDoomCtrlUnit_AttackCallbackEyeL(DevilDoomVarParam *param, int index)
        : BossCtrlUnit(param), DevilDoomCtrlUnit_AttackCallbackEye(param, index) {}
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(DevilDoomCtrlUnit_AttackCallbackEyeL, 0x20);

class DevilDoomCtrlUnit_AttackCallbackEyeR : public DevilDoomCtrlUnit_AttackCallbackEye {
  public:
    DevilDoomCtrlUnit_AttackCallbackEyeR(DevilDoomVarParam *param, int index)
        : BossCtrlUnit(param), DevilDoomCtrlUnit_AttackCallbackEye(param, index) {}
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(DevilDoomCtrlUnit_AttackCallbackEyeR, 0x20);

/* Constructor at 0x8030B1E4. */
class DevilDoomCtrlUnit_GetStatus : public DevilDoomCtrlUnit {
  public:
    DevilDoomCtrlUnit_GetStatus(DevilDoomVarParam *param);
    virtual ~DevilDoomCtrlUnit_GetStatus();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(DevilDoomCtrlUnit_GetStatus, 0x1C);

/* Constructor at 0x8030A8A0. */
class DevilDoomCtrlUnit_Move : public DevilDoomCtrlUnit {
  public:
    DevilDoomCtrlUnit_Move(DevilDoomVarParam *param);
    virtual ~DevilDoomCtrlUnit_Move();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(DevilDoomCtrlUnit_Move, 0x1C);

/* Constructor at 0x8030A568. */
class DevilDoomCtrlUnit_FixLookCharCamera : public DevilDoomCtrlUnit,
                                            public BossCtrlUnit_FixLookCharCamera {
  public:
    DevilDoomCtrlUnit_FixLookCharCamera(DevilDoomVarParam *param);
    virtual ~DevilDoomCtrlUnit_FixLookCharCamera() {}
    virtual bool Update(float arg) {
        return BossCtrlUnit_FixLookCharCamera::Update(arg);
    }
    virtual bool UpdateCondition();
};
CHECK_SIZEOF_GC(DevilDoomCtrlUnit_FixLookCharCamera, 0x4C);
CHECK_SIZEOF_PS2(DevilDoomCtrlUnit_FixLookCharCamera, 0x60);

/* Constructor at 0x8030A370. */
class DevilDoomCtrlUnit_AdjustEye : public DevilDoomCtrlUnit, public MotionCallbackContainer {
  public:
    DevilDoomCtrlUnit_AdjustEye(DevilDoomVarParam *param);
    virtual ~DevilDoomCtrlUnit_AdjustEye();
    virtual bool Update(float arg);
    virtual void OnMotionCallback(_stMtnCallbackParam &param);

    /* AdjustEye, AdjustNeck, BallControl and WingControl store the same kind of callback. The
     * temporary from GetMotionCallback is a function1, which the callback copies on assignment. The
     * motion node passes the address of that copy to DispatchMotionCallback. */
    /* 0x10 */ CallbackSlot<void, _stMtnCallbackParam &> m_callback;
    /* How far the open eyes are turned towards the target, from 0 to 1. */
    /* 0x1C */ float m_blend;
    /* The last Update step, used by the motion callback. */
    /* 0x20 */ float m_step;
    /* 0x24 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* The open eye's matrix, the effect's matrix source. */
    /* 0x2C */ Matrix34 m_effectMatrix;
};
CHECK_SIZEOF_GC(DevilDoomCtrlUnit_AdjustEye, 0x6C);
CHECK_SIZEOF_PS2(DevilDoomCtrlUnit_AdjustEye, 0x80);

/* Constructor at 0x80309D64. */
class DevilDoomCtrlUnit_AdjustNeck : public DevilDoomCtrlUnit, public MotionCallbackContainer {
  public:
    DevilDoomCtrlUnit_AdjustNeck(DevilDoomVarParam *param);
    virtual ~DevilDoomCtrlUnit_AdjustNeck();
    virtual bool Update(float arg);
    virtual void OnMotionCallback(_stMtnCallbackParam &param);

    /* 0x10 */ CallbackSlot<void, _stMtnCallbackParam &> m_callback;
    /* How far the neck is turned towards the target, from 0 to 1. */
    /* 0x1C */ float m_blend;
};
CHECK_SIZEOF(DevilDoomCtrlUnit_AdjustNeck, 0x30);

/* Constructor at 0x80309AC8. */
class DevilDoomCtrlUnit_CheckInterrupt : public DevilDoomCtrlUnit {
  public:
    DevilDoomCtrlUnit_CheckInterrupt(DevilDoomVarParam *param);
    virtual ~DevilDoomCtrlUnit_CheckInterrupt();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(DevilDoomCtrlUnit_CheckInterrupt, 0x1C);

/* Constructor at 0x80306E24. */
class DevilDoomCtrlUnit_BallControl : public DevilDoomCtrlUnit, public MotionCallbackContainer {
  public:
    DevilDoomCtrlUnit_BallControl(DevilDoomVarParam *param);
    virtual ~DevilDoomCtrlUnit_BallControl();
    virtual bool Update(float arg);
    virtual void OnMotionCallback(_stMtnCallbackParam &param);

    /* 0x10 */ _stMtnPlayWork *m_motion;
    /* The boss motion's node 1000, which the callback composes with this motion's nodes. */
    /* 0x14 */ MotionTransform *m_anchor;
    /* 0x18 */ CallbackSlot<void, _stMtnCallbackParam &> m_callback;
};
CHECK_SIZEOF(DevilDoomCtrlUnit_BallControl, 0x34);

/* Constructor at 0x80308234. */
class DevilDoomCtrlUnit_WingControl : public DevilDoomCtrlUnit,
                                      public AttackCallbackContainer,
                                      public MotionCallbackContainer {
  public:
    DevilDoomCtrlUnit_WingControl(DevilDoomVarParam *param);
    virtual ~DevilDoomCtrlUnit_WingControl();
    virtual bool Update(float arg);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnMotionCallback(_stMtnCallbackParam &param);

    /* The boss's command handler (name inferred): AnnounceAttackCommand opens the facing wing for
     * wingOpenTime + wingHoldTime seconds. */
    void OnCommand(CharCommand &command);
    /* Returns the wing angle in degrees for the boss's current heading (name and behaviour
     * inferred). */
    float CalcWingAngle();

    /* Each wing's blend ratio (name inferred): lowered while m_openTimers[i] > 0, raised back to 1
     * otherwise. */
    /* 0x14 */ float m_blendRatios[2];
    /* Each wing's health (name inferred); a wing with none left shows an effect instead. */
    /* 0x1C */ float m_wingHealth[2];
    /* Countdown timer in seconds per wing while open and vulnerable to damage (name inferred; set
     * by AnnounceAttackCommand, decremented in Update, and zeroed while m_wingsEnabled is clear for
     * a wing with health left). Left uninitialized by the constructor in matching builds (zeroed in
     * portable builds). */
    /* 0x24 */ float m_openTimers[2];
    /* 0x2C */ _stMtnPlayWork *m_motions[2];
    /* The boss motion's node 1001. */
    /* 0x34 */ MotionTransform *m_anchor;
    /* 0x38 */ CallbackSlot<void, _stMtnCallbackParam &> m_callback;
    /* 0x44 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x4C */ boost::shared_ptr<GiHPGaugeEnemy> m_gauges[2];
    /* 0x5C */ Matrix34 m_matrices[2];
    /* 0xBC */ boost::weak_ptr<Effect::System::EffectElement> m_effects[2];
};
CHECK_SIZEOF_GC(DevilDoomCtrlUnit_WingControl, 0xDC);
CHECK_SIZEOF_PS2(DevilDoomCtrlUnit_WingControl, 0x100);

/* Constructor at 0x80306B10. */
class DevilDoomCtrlUnit_Cloud : public DevilDoomCtrlUnit {
  public:
    DevilDoomCtrlUnit_Cloud(DevilDoomVarParam *param);
    virtual ~DevilDoomCtrlUnit_Cloud();
    virtual bool Update(float arg);

    /* 0x0C */ _stMtnPlayWork *m_motions[3];
    /* 0x18 */ RpClump *m_clumps[3];
    /* 0x24 */ MotionBinding *m_motionBindings[3];
};
CHECK_SIZEOF(DevilDoomCtrlUnit_Cloud, 0x40);

/* Constructor at 0x803068C4. */
class DevilDoomCtrlUnit_AdjustTarget : public DevilDoomCtrlUnit {
  public:
    DevilDoomCtrlUnit_AdjustTarget(DevilDoomVarParam *param);
    virtual ~DevilDoomCtrlUnit_AdjustTarget();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(DevilDoomCtrlUnit_AdjustTarget, 0x1C);

class DevilDoomCtrlUnit_CheckMotionAttribute : public DevilDoomCtrlUnit,
                                               public BossCtrlUnit_CheckMotionAttribute {
  public:
    DevilDoomCtrlUnit_CheckMotionAttribute(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param), BossCtrlUnit_CheckMotionAttribute(param) {}
    virtual ~DevilDoomCtrlUnit_CheckMotionAttribute() {}
    virtual bool Update(float arg) {
        return BossCtrlUnit_CheckMotionAttribute::Update(arg);
    }
    virtual void OnMotionEvent(u16 id, void *payload);
};
CHECK_SIZEOF(DevilDoomCtrlUnit_CheckMotionAttribute, 0x24);

/* Constructor at 0x803063A0. */
class DevilDoomCtrlUnit_DoomsEye : public DevilDoomCtrlUnit {
  public:
    DevilDoomCtrlUnit_DoomsEye(DevilDoomVarParam *param, u16 motionId);
    virtual ~DevilDoomCtrlUnit_DoomsEye();
    virtual bool Update(float arg);

    /* 0x0C */ _stMtnPlayWork *m_motion;
    /* 0x10 */ RpClump *m_clump;
    /* 0x14 */ MotionBinding *m_motionBinding;
    /* Start frame of the motion (MotionGetRange). */
    /* 0x18 */ float m_startFrame;
};
CHECK_SIZEOF(DevilDoomCtrlUnit_DoomsEye, 0x2C);

/* Constructor at 0x803093F4. */
class DevilDoomCtrlUnit_FireBreath : public DevilDoomCtrlUnit, public AttackCallbackContainer {
  public:
    DevilDoomCtrlUnit_FireBreath(DevilDoomVarParam *param, const Vector3 *position,
                                 const Vector3 *direction);
    virtual ~DevilDoomCtrlUnit_FireBreath();
    virtual bool Update(float arg);
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* Set once m_targetPosition is behind the breath origin so Update advances m_position instead
     * of m_tipPosition (member names below inferred). */
    /* 0x10 */ u8 m_retracting;
    /* Leading tip position of the breath. */
    /* 0x14 */ Vector3 m_tipPosition;
    /* 0x20 */ Vector3 m_position;
    /* 0x2C */ Vector3 m_direction;
    /* Point of the breath nearest to m_playerPosition (the sound source). */
    /* 0x38 */ Vector3 m_soundPosition;
    /* The breath matrix moved 50 units along its z axis (m_tipEffect follows it). */
    /* 0x44 */ Matrix34 m_effectMatrix;
    /* 0x74 */ Matrix34 m_matrix;
    /* Matrices for up to 16 fire segments spaced along the breath. */
    /* 0xA4 */ Matrix34 m_segmentMatrices[16];
    /* Number of active fire segments (0..16). */
    /* 0x3A4 */ int m_segmentCount;
    /* 0x3A8 */ boost::weak_ptr<Effect::System::EffectElement> m_tipEffect;
    /* 0x3B0 */ boost::weak_ptr<Effect::System::EffectElement> m_baseEffect;
    /* 0x3B8 */ boost::weak_ptr<Effect::System::EffectElement> m_segmentEffects[16];
    /* 0x438 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
};
CHECK_SIZEOF_GC(DevilDoomCtrlUnit_FireBreath, 0x450);
CHECK_SIZEOF_PS2(DevilDoomCtrlUnit_FireBreath, 0x590);

/* Constructor at 0x80324920. */
class DevilDoomCtrlUnit_PsychoObjectControl : public DevilDoomCtrlUnit {
  public:
    DevilDoomCtrlUnit_PsychoObjectControl(DevilDoomVarParam *param);
    virtual ~DevilDoomCtrlUnit_PsychoObjectControl();
    virtual bool Update(float arg);
    /* Places the objects of each list side by side by angle and sets m_psychoHasThrowable when a
     * list holds an object of category 2 or 3 (name inferred). */
    void ArrangeObjects();

    /* Set once Update has created the psycho objects (name inferred). */
    /* 0x0C */ u8 m_created;
};
CHECK_SIZEOF(DevilDoomCtrlUnit_PsychoObjectControl, 0x20);

/* A psycho object of the DEVIL_DOOM boss (class name from RTTI): a model that circles the boss
 * until DevilDoomCtrlUnit_PsychoObjectControl sends it towards the player, and breaks when it is
 * hit hard enough. The control creates the objects with a kind, an index into the table of kinds
 * in DevilDoomCtrlUnit_PsychoObject.cpp. The member names are inferred from what the functions do
 * with them; the regions marked unknown are not used by this file. */
class DevilDoomCtrlUnit_PsychoObject : public DevilDoomCtrlUnit, public AttackCallbackContainer {
  public:
    DevilDoomCtrlUnit_PsychoObject(DevilDoomVarParam *param, DevilDoomPsychoObjectLink **list,
                                   int kind);
    virtual ~DevilDoomCtrlUnit_PsychoObject();
    virtual bool Update(float arg);
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The point on the object's orbit around the boss (name inferred). */
    Vector3 GetOrbitPosition();
    /* Pulls the velocity towards the orbit position (name inferred). */
    void FollowOrbit(float arg);
    /* Adds gravity to the velocity (name inferred). */
    void Fall(float arg);

    /* 0x10 */ DevilDoomPsychoObjectLink m_link;
    /* 0x24 */ u8 field_0x24[4]; /* unknown */
    /* 0x28 */ float m_health;
    /* 0x2C */ float m_height;
    /* 0x30 */ float m_radius;
    /* 0x34 */ float m_time;
    /* 0x38 */ float m_bobPhase;
    /* 0x3C */ float m_bobHeight;
    /* 0x40 */ float m_bobPeriod;
    /* 0x44 */ float m_delay;
    /* 0x48 */ Vector3 m_position;
    /* 0x54 */ Angle3 m_rotation;
    /* 0x60 */ Vector3 m_velocity;
    /* 0x6C */ Vector3 m_spin;
    /* 0x78 */ Vector3 m_spinAcceleration;
    /* Set once the sound for a near pass has been checked (name inferred). */
    /* 0x84 */ u8 m_passChecked;
    /* 0x88 */ RpClump *m_clumps[2];
    /* 0x90 */ RwFrame *m_frames[2];
    /* 0x98 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0xA0 */ float m_alpha;
    /* 0xA4 */ float m_alphaSpeed;
    /* 0xA8 */ MaterialParam *m_materialParam;
    /* 0xAC */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0xB4 */ boost::shared_ptr<Target> m_target;
};
CHECK_SIZEOF_GC(DevilDoomCtrlUnit_PsychoObject, 0xCC);
CHECK_SIZEOF_PS2(DevilDoomCtrlUnit_PsychoObject, 0xF0);

/* A laser of the DEVIL_DOOM boss's bits (class name from RTTI): a beam that grows from a start
 * point along a direction, with an attacking collision object along it. It either keeps its own
 * start and direction or follows two vectors of its owner, and fades out when it is told to stop or
 * reaches the player behind its end. The member names are inferred from what the functions do with
 * them. */
class DevilDoomCtrlUnit_BitLaser : public DevilDoomCtrlUnit, public AttackCallbackContainer {
  public:
    /* A laser with a fixed start and direction (parameter names inferred). */
    DevilDoomCtrlUnit_BitLaser(DevilDoomVarParam *param, const Vector3 &start,
                               const Vector3 &direction, float maxLength);
    /* A laser that follows startSource and directionSource until the byte at stopFlag is set
     * (parameter names inferred). */
    DevilDoomCtrlUnit_BitLaser(DevilDoomVarParam *param, const Vector3 *startSource,
                               const Vector3 *directionSource, const u8 *stopFlag, float maxLength);
    virtual ~DevilDoomCtrlUnit_BitLaser();
    virtual bool Update(float arg);
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Creates the two effects and the attacking collision object (name inferred). */
    void Init();

    /* Set by the constructor that follows its owner's vectors. */
    /* 0x10 */ u8 m_follows;
    /* 0x11 */ u8 m_stopping;
    /* 0x14 */ const u8 *m_stopFlag;
    /* 0x18 */ float m_time;
    /* 0x1C */ float m_maxLength;
    /* 0x20 */ float m_length;
    /* The beam's width, from 0 to 1. */
    /* 0x24 */ float m_width;
    /* 0x28 */ Vector3 m_start;
    /* 0x34 */ const Vector3 *m_startSource;
    /* 0x38 */ Vector3 m_direction;
    /* 0x44 */ const Vector3 *m_directionSource;
    /* 0x48 */ Vector3 m_soundPosition;
    /* The beam's matrix: m_matrix, moved and scaled to the beam. */
    /* 0x54 */ Matrix34 m_beamMatrix;
    /* 0x84 */ Matrix34 m_matrix;
    /* 0xB4 */ boost::weak_ptr<Effect::System::EffectElement> m_beamEffect;
    /* 0xBC */ boost::weak_ptr<Effect::System::EffectElement> m_startEffect;
    /* 0xC4 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
};
CHECK_SIZEOF_GC(DevilDoomCtrlUnit_BitLaser, 0xDC);
CHECK_SIZEOF_PS2(DevilDoomCtrlUnit_BitLaser, 0x130);

/* One of the DEVIL_DOOM boss's bits (class name from RTTI): it appears at the nearest of three
 * points of the boss's model, moves to its place in its group (m_group, m_slot) and fires lasers at
 * the player by the attack pattern in DevilDoomVarParam::m_bitPattern. The member and method names
 * are inferred from what the functions do with them. */
class DevilDoomCtrlUnit_Bit : public DevilDoomCtrlUnit, public AttackCallbackContainer {
  public:
    /* Values of m_state and m_nextState (names inferred from DevilDoomCtrlUnit_Bit::Update and
     * OnDamage). An enum type: one byte in the PS2 release (SLUS-21261: lbu at 0x633328, sb at
     * 0x63336C and 0x633370), four bytes on GameCube. */
    enum State {
        STATE_NONE = 0,
        STATE_APPEAR = 1,
        STATE_AIM = 2,
        STATE_CHARGE = 3,
        STATE_LASER = 4,
        STATE_STOP_CHARGE = 5,
        STATE_BREAK = 6,
        STATE_REMOVE_RESPAWN = 7,
        STATE_REMOVE_DONE = 8,
        STATE_WAIT_DONE = 9,
        STATE_WAIT_RESPAWN = 10
    };

    DevilDoomCtrlUnit_Bit(DevilDoomVarParam *param, int group, int slot);
    virtual ~DevilDoomCtrlUnit_Bit();
    virtual bool Update(float arg);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Removes the bit without breaking it. */
    void Remove();
    /* Breaks the bit with an effect and a sound. */
    void Break();
    void StopCharge();
    void StartCharge();
    /* Creates the bit's effect, collision object and target once the boss's appear delay has run
     * out, and returns whether it did. */
    bool Appear();

    /* 0x10 */ int m_group;
    /* 0x14 */ int m_slot;
    /* 0x18 */ float m_health;
    /* 0x1C */ float m_timer;
    /* 0x20 */ Matrix34 m_matrix;
    /* m_matrix's rotation when the bit left its last place. */
    /* 0x50 */ Matrix34 m_previousRotation;
    /* The bit's position in its group's frame. */
    /* 0x80 */ Vector3 m_position;
    /* 0x8C */ Vector3 m_previousPosition;
    /* The change of the bit's angles in radians per second. */
    /* 0x98 */ Vector3 m_spin;
    /* The start and the direction or target of the bit's laser. */
    /* 0xA4 */ Vector3 m_laserStart;
    /* 0xB0 */ Vector3 m_laserTarget;
    /* See Update. */
    /* 0xBC */ State m_state;
    /* State entered when a charge or following laser is cut short (m_recall set or m_battleActive
     * clear), or when the following laser goes 100 beyond the player. */
    /* 0xC0 */ State m_nextState;
    /* 0xC4 */ boost::weak_ptr<Effect::System::EffectElement> m_bodyEffect;
    /* 0xCC */ boost::weak_ptr<Effect::System::EffectElement> m_chargeEffect;
    /* 0xD4 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0xDC */ boost::shared_ptr<Target> m_target;
    /* The stop flag of the bit's following laser. */
    /* 0xE4 */ u8 m_laserStopped;
};
CHECK_SIZEOF_GC(DevilDoomCtrlUnit_Bit, 0xF8);
CHECK_SIZEOF_PS2(DevilDoomCtrlUnit_Bit, 0x130);

/* The control of one group of bits (class name from RTTI): it creates the group's eight bits, turns
 * the group's frame and holds or releases its bits by the attack pattern. The member names are
 * inferred. */
class DevilDoomCtrlUnit_BitGroupControl : public DevilDoomCtrlUnit {
  public:
    DevilDoomCtrlUnit_BitGroupControl(DevilDoomVarParam *param, int index);
    virtual ~DevilDoomCtrlUnit_BitGroupControl();
    virtual bool Update(float arg);

    /* 0x0C */ u8 m_created;
    /* 0x10 */ float m_timer;
    /* 0x14 */ int m_index;
    /* 0x18 */ Vector3 m_position;
    /* 0x24 */ Vector3 m_previousPosition;
    /* 0x30 */ Matrix34 m_rotation;
    /* 0x60 */ Matrix34 m_previousRotation;
    /* 0x90 */ Vector3 m_scale;
    /* 0x9C */ Vector3 m_previousScale;
    /* 0xA8 */ Vector3 m_worldPosition;
};
CHECK_SIZEOF_GC(DevilDoomCtrlUnit_BitGroupControl, 0xC4);
CHECK_SIZEOF_PS2(DevilDoomCtrlUnit_BitGroupControl, 0x100);

/* The control of a bit attack (class name from RTTI): it holds all bits, arranges the groups for
 * the attack pattern and releases the groups over time. */
class DevilDoomCtrlUnit_BitAttackControl : public DevilDoomCtrlUnit {
  public:
    DevilDoomCtrlUnit_BitAttackControl(DevilDoomVarParam *param);
    virtual ~DevilDoomCtrlUnit_BitAttackControl();
    virtual bool Update(float arg);
    /* Puts the groups back in their places and ends the attack (name inferred). */
    void Finish();

    /* 0x0C */ float m_timer; /* name inferred */
};
CHECK_SIZEOF(DevilDoomCtrlUnit_BitAttackControl, 0x20);

#endif
