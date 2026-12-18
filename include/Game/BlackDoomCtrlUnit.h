#ifndef GAME_BLACKDOOMCTRLUNIT_H
#define GAME_BLACKDOOMCTRLUNIT_H

#include "Game/AttackCallbackContainer.h"
#include "Game/BlackDoomVarParam.h"
#include "Game/BossCtrlUnit.h"
#include "Game/CharaColliBase.h"
#include "Game/EffectElement.h"
#include "Game/Target.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpClump;
struct RwFrame;
struct _stMtnPlayWork;
struct Unk801A35ACParameters;
class Unk80015A7C;

/* The control units of the BLACK_DOOM boss (class names and bases from RTTI). Except where noted,
 * the constructors and destructors are defined in the boss's control-unit file, which starts at
 * 0x8027F1B4; the parameter types are inferred from the boss task, which passes its
 * BlackDoomVarParam. */

/* The base of the boss's units. The constructor (0x8027F56C) keeps param at 0x8. When it
 * constructs the virtual base itself, it passes the word at 0x8 before storing param there; every
 * unit the boss creates constructs the virtual base itself, so that path is never taken. */
class BlackDoomCtrlUnit : public virtual BossCtrlUnit {
  public:
    BlackDoomCtrlUnit(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit();

    /* 0x08 */ BlackDoomVarParam *m_blackDoomParam;
};
CHECK_SIZEOF(BlackDoomCtrlUnit, 0x1C);

/* A boomerang thrown by an alter ego (behaviour from the bodies; member names inferred). It
 * moves along m_velocity, turning its velocity at the ground, and creates an attacking probe at
 * the player once the player is within m_radius; it ends after m_params.field_0x64. */
class BlackDoomCtrlUnit_Boomerang : public BlackDoomCtrlUnit, public AttackCallbackContainer {
  public:
    BlackDoomCtrlUnit_Boomerang(BlackDoomVarParam *param, const Fn8040Vector3 *position,
                                const Fn8040Vector3 *velocity);
    virtual ~BlackDoomCtrlUnit_Boomerang();
    virtual bool Update(float arg);
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x10 */ float m_radius;
    /* 0x14 */ u8 field_0x14[0x1C - 0x14]; /* unknown */
    /* 0x1C */ float m_time;
    /* 0x20 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x28 */ Fn8040Vector3 m_velocity;
    /* 0x34 */ Fn8040Vector3 m_position;
    /* Update stores the position after each move here, the attack callback the hit position. */
    /* 0x40 */ Fn8040Vector3 field_0x40;
    /* 0x4C */ u8 field_0x4C[0x58 - 0x4C]; /* unknown */
    /* 0x58 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
};
CHECK_SIZEOF(BlackDoomCtrlUnit_Boomerang, 0x70);

/* A meteor sent by an alter ego (behaviour from the bodies; member names inferred). It moves
 * along m_velocity with an attacking probe and a lock-on target at its position until it hits the
 * ground, is hit or hits, or leaves a radius of 1500 around the origin. */
class BlackDoomCtrlUnit_Meteor : public BlackDoomCtrlUnit, public AttackCallbackContainer {
  public:
    BlackDoomCtrlUnit_Meteor(BlackDoomVarParam *param, const Fn8040Vector3 *position,
                             const Fn8040Vector3 *velocity);
    virtual ~BlackDoomCtrlUnit_Meteor();
    virtual bool Update(float arg);
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void fn_8023357C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* The fade of the clump, 0 to m_params.field_0x70: Update raises it while the alter ego
     * appears and lowers it after its attack, and stores it as the alpha of field_0x18 (name inferred). */
    /* 0x10 */ float m_fade;
    /* Set by either attack callback; the next update ends the unit. */
    /* 0x14 */ u8 m_hit;
    /* 0x18 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x20 */ Fn8040Vector3 m_velocity;
    /* 0x2C */ Fn8040Vector3 m_position;
    /* 0x38 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* 0x40 */ boost::shared_ptr<Target> m_target;
};
CHECK_SIZEOF(BlackDoomCtrlUnit_Meteor, 0x58);

/* A disk thrown by an alter ego (behaviour from the bodies; member names inferred). It flies
 * along its velocity, stops falling at 40 below the variables' field_0xF0.y, and creates an
 * attacking probe at the player once the player, in the disk's local space, is within its radius
 * and less than 10 from the plane x = 0 (an absolute local x test). */
class BlackDoomCtrlUnit_Disk : public BlackDoomCtrlUnit, public AttackCallbackContainer {
  public:
    BlackDoomCtrlUnit_Disk(BlackDoomVarParam *param, const Fn8040Vector3 *position,
                           Fn8040Vector3 *velocity);
    virtual ~BlackDoomCtrlUnit_Disk();
    virtual bool Update(float arg);
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Rebuilds m_matrix and m_effectMatrix from the position, the effect offset and the heading
     * of the velocity. */
    void fn_80280B68();

    /* 0x10 */ float m_radius;
    /* Set once the disk has hit the ground; m_travel then counts the distance since. */
    /* 0x14 */ u8 m_landed;
    /* 0x18 */ float m_travel;
    /* 0x1C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x24 */ Fn8040Vector3 m_velocity;
    /* 0x30 */ Fn8040Vector3 m_position;
    /* 0x3C */ Fn8040Matrix34 m_matrix;
    /* 0x6C */ Fn8040Matrix34 m_effectMatrix;
    /* 0x9C */ Fn8040Vector3 m_previousPosition;
    /* 0xA8 */ Fn8040Vector3 m_effectOffset;
    /* 0xB4 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
};
CHECK_SIZEOF(BlackDoomCtrlUnit_Disk, 0xCC);

/* Constructor at 0x802822F8. */
class BlackDoomCtrlUnit_AttackCallback : public BlackDoomCtrlUnit, public AttackCallbackContainer {
  public:
    BlackDoomCtrlUnit_AttackCallback(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_AttackCallback();
    virtual bool Update(float arg);
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void fn_8023357C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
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
    virtual bool fn_80291514();
};
CHECK_SIZEOF(BlackDoomCtrlUnit_FixLookCharCamera, 0x4C);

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
    /* Plays sound 0x803B at the boss for event 0x5001 with payload 0x3B, and keeps the payload
     * of event 0x5000 in BlackDoomVarParam::field_0x284. */
    virtual void OnMotionEvent(u16 id, void *payload);
};
CHECK_SIZEOF(BlackDoomCtrlUnit_CheckMotionAttribute, 0x24);

/* Constructor at 0x8027F3C4. It keeps a clone of resource 7 of resource key 0x16 at 0xC and, when
 * the clone exists, its animation player at 0x10 (only when the variables' word at 0x3C is set)
 * and its render parameters at 0x14 (behaviour and member names inferred). */
class BlackDoomCtrlUnit_DispAura : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_DispAura(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_DispAura();
    virtual bool Update(float arg);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ Unk80015A7C *m_motion;
    /* 0x14 */ Unk801A35ACParameters *m_parameters;
};
CHECK_SIZEOF(BlackDoomCtrlUnit_DispAura, 0x28);

/* Constructor at 0x8027F770. It keeps a clone of resource 6 of resource key 0x16 at 0xC and, when
 * the clone exists, the clone's frame (its word at 0x4) at 0x10 and its render parameters at 0x14
 * (behaviour and member names inferred). */
class BlackDoomCtrlUnit_DispEye : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_DispEye(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_DispEye();
    virtual bool Update(float arg);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ RwFrame *m_frame;
    /* 0x14 */ Unk801A35ACParameters *m_parameters;
};
CHECK_SIZEOF(BlackDoomCtrlUnit_DispEye, 0x28);

/* An alter ego of the boss (constructor 0x802C0B2C, in a separate file). The constructor takes the
 * next slot of BlackDoomVarParam::m_alterEgos and stores its index at 0xC. At the limit it
 * stores -1 and returns. Otherwise it clones the resource of key 0x16 whose index is the first
 * word of the boss's parameter table. It creates the clone's render parameters, the motion named
 * by the second word and an animation player (behaviour and member names inferred). */
class BlackDoomCtrlUnit_AlterEgo : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_AlterEgo(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_AlterEgo();
    virtual bool Update(float arg);

    /* Sets field_0x28 to five points around the alter ego's slot position, turned with it
     * (behaviour from its body; name unknown). */
    void fn_802BF494();
    /* Sets the first two words of field_0x28 to the two hand points, like fn_802BF494 (behaviour
     * from its body; name unknown). */
    void fn_802BF5F0();
    /* Places the motion at the slot's position and angle, advances it at the game speed, updates
     * field_0x20 and keeps the payload of event 0x5000 in field_0x24 (behaviour from its body;
     * name unknown). Update passes its frame time, which this function does not read (the parameter
     * is kept for the call sites, which load it into f1). */
    void fn_802BF6E4(float arg);
    /* Turns the slot's angle toward field_0x124 of the variables by at most the boss's turn
     * speed (m_params.field_0x10, in degrees) times arg (behaviour from its body; name unknown). */
    void fn_802BF7E8(float arg);

    /* 0x0C */ s32 m_slot;
    /* The fade of the clump, 0 to m_params.field_0x70: Update raises it while the alter ego
     * appears and lowers it after its attack, and stores it as the alpha of field_0x18 (name inferred). */
    /* 0x10 */ float m_fade;
    /* 0x14 */ RpClump *m_clump;
    /* 0x18 */ Unk801A35ACParameters *field_0x18;
    /* 0x1C */ _stMtnPlayWork *field_0x1C; /* the motion fn_8041B908 returns */
    /* 0x20 */ Unk80015A7C *field_0x20;
    /* The payload of the last motion event 0x5000 (fn_802BF6E4). */
    /* 0x24 */ UnkMotionEventPayload_802A5A20 *field_0x24;
    /* 0x28 */ Fn8040Vector3 field_0x28[5];
    /* 0x64 */ boost::weak_ptr<Effect::System::EffectElement> field_0x64[5];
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
CHECK_SIZEOF(BlackDoomCtrlUnit_AlterEgo, 0xAC);

#endif
