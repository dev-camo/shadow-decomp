#ifndef GAME_BOSS_BLACKDOOM_BLACKDOOMCTRLUNIT_H
#define GAME_BOSS_BLACKDOOM_BLACKDOOMCTRLUNIT_H

#include "Game/Boss/AttackCallbackContainer.h"
#include "Game/Boss/BlackDoom/BlackDoomVarParam.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Common/Target.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpClump;
struct RwFrame;
struct _stMtnPlayWork;
struct MaterialParam;
class MotionBinding;

/* The control units of the BLACK_DOOM boss (class names and bases from RTTI). Except where noted,
 * the constructors and destructors are defined in the boss's control-unit file, which starts at
 * 0x8027F1B4; the parameter types are inferred from the boss task, which passes its
 * BlackDoomVarParam. */

/* The base of the boss's units. The constructor and the destructor are inline, as in the base units
 * of the other bosses: their copies (0x8027F56C and 0x8027F340) follow the constructor and the
 * destructor of BlackDoomCtrlUnit_DispAura, the first functions that call them, and the North
 * American Xbox release expands the constructor in the unit of BlackDoom.cpp (0xED3B0 and
 * 0xED460). */
class BlackDoomCtrlUnit : public virtual BossCtrlUnit {
  public:
    /* Mode numbers stored in BossVarParam::m_mode and m_nextMode (names inferred from the
     * BlackDoomModeCtrlUnit_* RTTI class names). */
    enum Mode {
        MODE_NONE = 0,
        MODE_EDIT = 1,
        MODE_WAIT = 2,
        MODE_GET_COMBO = 3,
        MODE_GET_ATK = 4,
        MODE_ATK_READY = 5,
        MODE_ATK_DISK = 6,
        MODE_ATK_METEOR = 7,
        MODE_ATK_BOOMERANG = 8,
        MODE_START = 9,
        MODE_BELOW_HALF = 10,
        MODE_DEATH = 11,
        MODE_MOVETEST = 12
    };

    //! @bug The virtual base is given m_blackDoomParam before it is set. The read never happens:
    //! BlackDoomCtrlUnit is abstract, so the most derived unit always constructs BossCtrlUnit
    //! itself.
#ifdef SHADOW_MATCHING
    BlackDoomCtrlUnit(BlackDoomVarParam *param)
        : BossCtrlUnit(m_blackDoomParam), m_blackDoomParam(param) {}
#else
    BlackDoomCtrlUnit(BlackDoomVarParam *param) : BossCtrlUnit(param), m_blackDoomParam(param) {}
#endif
    virtual ~BlackDoomCtrlUnit() {}

    /* 0x08 */ BlackDoomVarParam *m_blackDoomParam;
};
CHECK_SIZEOF(BlackDoomCtrlUnit, 0x1C);

/* A boomerang thrown by Black Doom or an alter ego (behaviour from the bodies; member names
 * inferred). It moves along m_velocity, turning its velocity at the ground, and creates an
 * attacking collision object at the player once the player is within m_radius; it ends after
 * m_params.boomerangLifetime. */
class BlackDoomCtrlUnit_Boomerang : public BlackDoomCtrlUnit, public AttackCallbackContainer {
  public:
    BlackDoomCtrlUnit_Boomerang(BlackDoomVarParam *param, const Vector3 *position,
                                const Vector3 *velocity);
    virtual ~BlackDoomCtrlUnit_Boomerang();
    virtual bool Update(float arg);
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x10 */ float m_radius;
    /* 0x14 */ u8 field_0x14[0x1C - 0x14]; /* unknown */
    /* 0x1C */ float m_time;
    /* 0x20 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x28 */ Vector3 m_velocity;
    /* 0x34 */ Vector3 m_position;
    /* Update stores the position after each move here, OnHitBefore the hit position. */
    /* 0x40 */ Vector3 m_lastPosition;
    /* Unread Vector3: 0x10 bytes wide in the PS2 release (SLUS-21261), placing m_colli at 0x70
     * (0x561F70). */
    /* 0x4C */ Vector3 field_0x4C;
    /* 0x58 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
};
CHECK_SIZEOF_GC(BlackDoomCtrlUnit_Boomerang, 0x70);
CHECK_SIZEOF_PS2(BlackDoomCtrlUnit_Boomerang, 0x90);

/* A meteor sent by Black Doom or an alter ego (behaviour from the bodies; member names inferred).
 * It moves along m_velocity with an attacking collision object and a lock-on target at its position
 * until it hits the ground, is hit or hits, or leaves a radius of 1500 around the origin. */
class BlackDoomCtrlUnit_Meteor : public BlackDoomCtrlUnit, public AttackCallbackContainer {
  public:
    BlackDoomCtrlUnit_Meteor(BlackDoomVarParam *param, const Vector3 *position,
                             const Vector3 *velocity);
    virtual ~BlackDoomCtrlUnit_Meteor();
    virtual bool Update(float arg);
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x10 */ u8 field_0x10[0x14 - 0x10]; /* unknown */
    /* Set by OnHitBefore and OnDamage; the next update ends the unit. */
    /* 0x14 */ u8 m_hit;
    /* 0x18 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x20 */ Vector3 m_velocity;
    /* 0x2C */ Vector3 m_position;
    /* 0x38 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x40 */ boost::shared_ptr<Target> m_target;
};
CHECK_SIZEOF_GC(BlackDoomCtrlUnit_Meteor, 0x58);
CHECK_SIZEOF_PS2(BlackDoomCtrlUnit_Meteor, 0x60);

/* A disk thrown by Black Doom or an alter ego (behaviour from the bodies; member names inferred).
 * It flies along its velocity, stops falling at 40 below the variables' m_homePosition.y, and
 * creates an attacking collision object at the player once the player, in the disk's local space,
 * is within its radius and less than 10 from the plane x = 0 (an absolute local x test). */
class BlackDoomCtrlUnit_Disk : public BlackDoomCtrlUnit, public AttackCallbackContainer {
  public:
    BlackDoomCtrlUnit_Disk(BlackDoomVarParam *param, const Vector3 *position, Vector3 *velocity);
    virtual ~BlackDoomCtrlUnit_Disk();
    virtual bool Update(float arg);
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Rebuilds m_matrix at m_position and m_effectMatrix at m_position + m_effectOffset, both
     * rotated about Y by atan2(-m_velocity.x, -m_velocity.z) (name inferred; behaviour from the
     * body). */
    void UpdateMatrices();

    /* 0x10 */ float m_radius;
    /* Set once the disk has hit the ground; m_travel then counts the distance since. */
    /* 0x14 */ u8 m_landed;
    /* 0x18 */ float m_travel;
    /* 0x1C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x24 */ Vector3 m_velocity;
    /* 0x30 */ Vector3 m_position;
    /* 0x3C */ Matrix34 m_matrix;
    /* 0x6C */ Matrix34 m_effectMatrix;
    /* 0x9C */ Vector3 m_previousPosition;
    /* 0xA8 */ Vector3 m_effectOffset;
    /* 0xB4 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
};
CHECK_SIZEOF_GC(BlackDoomCtrlUnit_Disk, 0xCC);
CHECK_SIZEOF_PS2(BlackDoomCtrlUnit_Disk, 0x110);

/* Constructor at 0x802822F8. */
class BlackDoomCtrlUnit_AttackCallback : public BlackDoomCtrlUnit, public AttackCallbackContainer {
  public:
    BlackDoomCtrlUnit_AttackCallback(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_AttackCallback();
    virtual bool Update(float arg);
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(BlackDoomCtrlUnit_AttackCallback, 0x20);

/* Constructor at 0x8028284C. */
class BlackDoomCtrlUnit_GetStatus : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_GetStatus(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_GetStatus();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackDoomCtrlUnit_GetStatus, 0x1C);

/* Constructor at 0x80281EEC. */
class BlackDoomCtrlUnit_Move : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_Move(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_Move();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackDoomCtrlUnit_Move, 0x1C);

/* Constructor at 0x80281488. */
class BlackDoomCtrlUnit_FixLookCharCamera : public BlackDoomCtrlUnit,
                                            public BossCtrlUnit_FixLookCharCamera {
  public:
    BlackDoomCtrlUnit_FixLookCharCamera(BlackDoomVarParam *param);
    /* Inline: the kept copies follow the file's other code (0x80282A50 and 0x80282A2C). */
    virtual ~BlackDoomCtrlUnit_FixLookCharCamera() {}
    virtual bool Update(float arg) {
        return BossCtrlUnit_FixLookCharCamera::Update(arg);
    }
    virtual bool UpdateCondition();
};
CHECK_SIZEOF_GC(BlackDoomCtrlUnit_FixLookCharCamera, 0x4C);
CHECK_SIZEOF_PS2(BlackDoomCtrlUnit_FixLookCharCamera, 0x60);

/* The constructor is inline; the linker keeps the copy in the BLACK_DOOM unit (0x802833BC). */
class BlackDoomCtrlUnit_CheckMotionAttribute : public BlackDoomCtrlUnit,
                                               public BossCtrlUnit_CheckMotionAttribute {
  public:
    BlackDoomCtrlUnit_CheckMotionAttribute(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param), BossCtrlUnit_CheckMotionAttribute(param) {}
    /* Inline: the kept copies follow the file's other code (0x80282984 and 0x80282960). */
    virtual ~BlackDoomCtrlUnit_CheckMotionAttribute() {}
    virtual bool Update(float arg) {
        return BossCtrlUnit_CheckMotionAttribute::Update(arg);
    }
    /* Plays SE_ZG059_THEEND at the boss for MOTION_EVENT_SOUND_FRAME with the number 0x3B, and
     * keeps the payload of MOTION_EVENT_ATTRIBUTE in BlackDoomVarParam::m_motionAttribute. */
    virtual void OnMotionEvent(u16 id, void *payload);
};
CHECK_SIZEOF(BlackDoomCtrlUnit_CheckMotionAttribute, 0x24);

/* Constructor at 0x8027F3C4. It keeps a clone of BLACKDOOMGLARE.DFF at 0xC and, when the clone
 * exists, its motion binding at 0x10 (only when the variables' word at 0x3C is set) and its render
 * parameters at 0x14 (behaviour and member names inferred). */
class BlackDoomCtrlUnit_DispAura : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_DispAura(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_DispAura();
    virtual bool Update(float arg);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ MotionBinding *m_motionBinding;
    /* 0x14 */ MaterialParam *m_materialParam;
};
CHECK_SIZEOF(BlackDoomCtrlUnit_DispAura, 0x28);

/* Constructor at 0x8027F770. It keeps a clone of BLACKDOOMEYE.DFF at 0xC and, when the clone
 * exists, the clone's frame (its word at 0x4) at 0x10 and its render parameters at 0x14 (behaviour
 * and member names inferred). */
class BlackDoomCtrlUnit_DispEye : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_DispEye(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_DispEye();
    virtual bool Update(float arg);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ RwFrame *m_frame;
    /* 0x14 */ MaterialParam *m_materialParam;
};
CHECK_SIZEOF(BlackDoomCtrlUnit_DispEye, 0x28);

/* An alter ego of the boss (constructor 0x802C0B2C, in a separate file). The constructor takes the
 * next slot of BlackDoomVarParam::m_alterEgos and stores its index at 0xC. At the limit it stores
 * -1 and returns. Otherwise it clones the boss's own model (BossParamTable::modelIndex). It creates
 * the clone's render parameters, a motion for the boss's bones (BossParamTable::boneIndex) and a
 * motion binding (behaviour and member names inferred). */
class BlackDoomCtrlUnit_AlterEgo : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_AlterEgo(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_AlterEgo();
    virtual bool Update(float arg);

    /* Sets m_points to five points around the alter ego's slot position, turned with it
     * (behaviour from its body; name inferred after BlackDoomModeCtrlUnit_ATK_METEOR). */
    void UpdateMeteorPoints();
    /* Sets the first two vectors of m_points (0x28 and 0x34) to the two hand offsets transformed
     * by the alter ego's slot position and rotation, distinct from the five meteor offsets of
     * UpdateMeteorPoints (behaviour from its body; name inferred after
     * BlackDoomModeCtrlUnit_ATK_DISK). */
    void UpdateDiskHands();
    /* Places the motion at the slot's position and angle, advances it at the game speed, updates
     * m_motionBinding and keeps the payload of MOTION_EVENT_ATTRIBUTE in m_motionAttribute
     * (behaviour from its body; name inferred). Update passes its frame time, which this function
     * does not read (the parameter is kept for the call sites, which load it into f1). */
    void UpdateMotion(float arg);
    /* Turns the slot's angle toward m_targetPosition of the variables by at most the boss's turn
     * speed (m_params.turnSpeed, in degrees) times arg (behaviour from its body; name
     * inferred). */
    void TurnTowardTarget(float arg);

    /* 0x0C */ s32 m_slot;
    /* The fade of the clump, 0 to m_params.alterEgoMaxAlpha: Update raises it while the alter ego
     * appears, lowers it after its attack and stores it as the alpha of m_materialParam (name
     * inferred). */
    /* 0x10 */ float m_fade;
    /* 0x14 */ RpClump *m_clump;
    /* 0x18 */ MaterialParam *m_materialParam;
    /* Motion work returned by stMtnCreatePlayWork (name inferred). */
    /* 0x1C */ _stMtnPlayWork *m_playWork;
    /* 0x20 */ MotionBinding *m_motionBinding;
    /* The payload of the last MOTION_EVENT_ATTRIBUTE (UpdateMotion; name inferred). */
    /* 0x24 */ const EnemyMotionAttribute *m_motionAttribute;
    /* 0x28 */ Vector3 m_points[5];
    /* 0x64 */ boost::weak_ptr<Effect::System::EffectElement> m_effects[5];
    /* The meteor attack's wait until the next meteor (names of 0x8C to 0x98 inferred from the
     * same members of BlackDoomModeCtrlUnit_ATK_METEOR and BlackDoomModeCtrlUnit_ATK_DISK). */
    /* 0x8C */ float m_time;
    /* 0x90 */ bool m_dropping;
    /* 0x91 */ bool m_charging;
    /* The disks or meteors still to throw. */
    /* 0x94 */ s32 m_remaining;
    /* The hand of the next disk (0 or 1) or the point of the next meteor (0 to 4). */
    /* 0x98 */ s32 m_point;
};
CHECK_SIZEOF_GC(BlackDoomCtrlUnit_AlterEgo, 0xAC);
CHECK_SIZEOF_PS2(BlackDoomCtrlUnit_AlterEgo, 0xD0);

#endif
