#ifndef GAME_BLACKBULLCTRLUNIT_H
#define GAME_BLACKBULLCTRLUNIT_H

#include "Game/BlackBull0412CtrlUnit.h"
#include "Game/AttackCallbackContainer.h"
#include "Game/MotionCallbackContainer.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* BlackBullCtrlUnit_Dizzy (class name from RTTI): counts m_time down from the variables'
 * field_0xEC while lowering the boss by m_rate per unit of time, so that it has dropped by
 * field_0xF0 when the time runs out (behaviour inferred). */
class BlackBullCtrlUnit_Dizzy : public BlackBullCtrlUnit {
  public:
    BlackBullCtrlUnit_Dizzy(BlackBullVarParam *param);
    virtual ~BlackBullCtrlUnit_Dizzy();
    virtual bool Update(float arg);

    /* 0x0C */ float m_time;
    /* 0x10 */ float m_rate;
};
CHECK_SIZEOF(BlackBullCtrlUnit_Dizzy, 0x24);

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

/* BlackBullCtrlUnit_WallFire (class name from RTTI): a wall of fire that moves from position along
 * m_velocity with an effect turned to face the way it moves. Each update it replaces its attacking
 * probe with one at the variables' field_0x150 while that point is inside the wall (within 100
 * across, within field_0xBC along it and 60 inside the height field_0xC0); it ends more than
 * sqrt(1280000) from the origin (behaviour from the bodies; member names inferred). */
class BlackBullCtrlUnit_WallFire : public BlackBullCtrlUnit, public AttackCallbackContainer {
  public:
    BlackBullCtrlUnit_WallFire(BlackBullVarParam *param, const Fn8040Vector3 *position,
                               const Fn8040Vector3 *velocity);
    virtual ~BlackBullCtrlUnit_WallFire();
    virtual bool Update(float arg);
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x10 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x18 */ Fn8040Vector3 m_position;
    /* 0x24 */ Fn8040Vector3 m_start;
    /* 0x30 */ Fn8040Vector3 m_velocity;
    /* 0x3C */ float m_yaw;
    /* 0x40 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
};
CHECK_SIZEOF(BlackBullCtrlUnit_WallFire, 0x58);

/* BlackBullCtrlUnit_WaveRingFire (class name from RTTI): a ring of fire that grows from m_center
 * by m_growth per unit of time, with an effect drawn through m_matrix. While the variables'
 * field_0x150 is at the ring's edge (within field_0xC0 inside 120 times the scale, and within
 * field_0xBC of its height) it has an attacking probe there. It ends when the ring's radius passes
 * field_0xB8, then sends two walls of fire across the arena if m_spawnWalls is set (behaviour from
 * the bodies; member names inferred). */
class BlackBullCtrlUnit_WaveRingFire : public BlackBullCtrlUnit, public AttackCallbackContainer {
  public:
    BlackBullCtrlUnit_WaveRingFire(BlackBullVarParam *param, const Fn8040Vector3 *center,
                                   int spawnWalls);
    virtual ~BlackBullCtrlUnit_WaveRingFire();
    virtual bool Update(float arg);
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x10 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x18 */ Fn8040Matrix34 m_matrix;
    /* 0x48 */ Fn8040Vector3 m_center;
    /* 0x54 */ float m_scale;
    /* 0x58 */ float m_growth;
    /* 0x5C */ int m_spawnWalls;
    /* 0x60 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
};
CHECK_SIZEOF(BlackBullCtrlUnit_WaveRingFire, 0x78);

/* BlackBullCtrlUnit_FireExplosion (class name from RTTI): an explosion at m_center with an effect
 * scaled to m_maxRadius / 50. After 0.167 its radius jumps from -1 to m_maxRadius; while the
 * variables' field_0x150 is within that radius it has an attacking probe there. It ends after 0.5
 * (behaviour from the bodies; member names inferred). */
class BlackBullCtrlUnit_FireExplosion : public BlackBullCtrlUnit, public AttackCallbackContainer {
  public:
    BlackBullCtrlUnit_FireExplosion(BlackBullVarParam *param, const Fn8040Vector3 *center,
                                    float maxRadius);
    virtual ~BlackBullCtrlUnit_FireExplosion();
    virtual bool Update(float arg);
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x10 */ float m_radius;
    /* 0x14 */ float m_maxRadius;
    /* 0x18 */ float m_time;
    /* 0x1C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x24 */ Fn8040Vector3 m_center;
    /* 0x30 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
};
CHECK_SIZEOF(BlackBullCtrlUnit_FireExplosion, 0x48);

/* BlackBullCtrlUnit_FireBall (class name from RTTI): a fireball of radius m_radius that flies from
 * m_start along m_velocity with an attacking probe at m_position. When it hits the ground it
 * leaves a fire explosion (m_kind 0) or a wave ring of fire without (1) or with (2) walls; it also
 * ends m_blackBullParam->field_0xD4 from where it started (behaviour from the bodies; member names
 * inferred). */
class BlackBullCtrlUnit_FireBall : public BlackBullCtrlUnit, public AttackCallbackContainer {
  public:
    BlackBullCtrlUnit_FireBall(BlackBullVarParam *param, const Fn8040Vector3 *position,
                               const Fn8040Vector3 *velocity, int kind);
    virtual ~BlackBullCtrlUnit_FireBall();
    virtual bool Update(float arg);
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void fn_8023357C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x10 */ float m_radius;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ int m_kind;
    /* 0x1C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x24 */ Fn8040Vector3 m_velocity;
    /* 0x30 */ Fn8040Vector3 m_start;
    /* 0x3C */ Fn8040Vector3 m_position;
    /* 0x48 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
};
CHECK_SIZEOF(BlackBullCtrlUnit_FireBall, 0x60);

/* BlackBullCtrlUnit_AttackCallback (class name from RTTI): the base of the units that take the
 * hits on one of the boss's probes. Its constructor sets the two callbacks of the attack of probe
 * number index of the variables' field_0x54 to this unit's container functions. The destructor and
 * Update are inline; the copies the linker keeps are at USA (GUPE8P) 0x80232AB0 (destructor) and
 * 0x80233580 (Update). */
class BlackBullCtrlUnit_AttackCallback : public BlackBullCtrlUnit, public AttackCallbackContainer {
  public:
    BlackBullCtrlUnit_AttackCallback(BlackBullVarParam *param, int index);
    virtual ~BlackBullCtrlUnit_AttackCallback() {}
    virtual bool Update(float arg) {
        return false;
    }
};
CHECK_SIZEOF(BlackBullCtrlUnit_AttackCallback, 0x20);

/* The hit units of the boss's body, eye and other probes (class names from RTTI). Their
 * constructors are inline (the copies the linker keeps are at USA (GUPE8P) 0x80232BD8, 0x80232B48
 * and 0x80232A20); their destructors are implicit.
 * A hit while the variables' field_0x19 is set is ignored (result 5). The body and other probes
 * only show the damage effect; the eye takes the damage (behaviour from the bodies). */
class BlackBullCtrlUnit_AttackCallbackBody : public BlackBullCtrlUnit_AttackCallback {
  public:
    BlackBullCtrlUnit_AttackCallbackBody(BlackBullVarParam *param, int index)
        : BossCtrlUnit(param), BlackBullCtrlUnit_AttackCallback(param, index) {}
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void fn_8023357C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(BlackBullCtrlUnit_AttackCallbackBody, 0x20);

class BlackBullCtrlUnit_AttackCallbackEye : public BlackBullCtrlUnit_AttackCallback {
  public:
    BlackBullCtrlUnit_AttackCallbackEye(BlackBullVarParam *param, int index)
        : BossCtrlUnit(param), BlackBullCtrlUnit_AttackCallback(param, index) {}
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void fn_8023357C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(BlackBullCtrlUnit_AttackCallbackEye, 0x20);

class BlackBullCtrlUnit_AttackCallbackOther : public BlackBullCtrlUnit_AttackCallback {
  public:
    BlackBullCtrlUnit_AttackCallbackOther(BlackBullVarParam *param, int index)
        : BossCtrlUnit(param), BlackBullCtrlUnit_AttackCallback(param, index) {}
    virtual void fn_80233574(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void fn_8023357C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(BlackBullCtrlUnit_AttackCallbackOther, 0x20);

/* BlackBullCtrlUnit_GetStatus (class name from RTTI): copies the player's position to the
 * variables' field_0x150 and, unless field_0x122 is set, to the target field_0x138, which follows
 * the player at most field_0xDC per unit of time (field_0x144 keeps the previous target). It
 * stores two player flags (fn_800B79C0, fn_800B7AD0) in field_0x168 and field_0x169, the flat
 * distance to the target in field_0x15C and the yaws of the target from the origin, of the target
 * from the boss and of the boss from the origin in field_0x160, field_0x164 and field_0x11C
 * (behaviour from the body). */
class BlackBullCtrlUnit_GetStatus : public BlackBullCtrlUnit {
  public:
    BlackBullCtrlUnit_GetStatus(BlackBullVarParam *param);
    virtual ~BlackBullCtrlUnit_GetStatus();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBullCtrlUnit_GetStatus, 0x1C);

/* BlackBullCtrlUnit_Move (class name from RTTI): unless field_0x120 is set, pulls the boss
 * towards the variables' field_0xFC like a damped spring (stiffness field_0x74, damping
 * field_0x78, velocity field_0x128) and, unless field_0x121 is set, turns it the same way towards
 * the yaw field_0x164 (stiffness field_0x80, damping field_0x84, turn rate field_0x134). Moving
 * with field_0x123 set and further than field_0x7C away, it faces where it moves instead. It
 * stores the distance in field_0x114 and the yaw still to turn, in -pi..pi, in field_0x118
 * (behaviour from the body). */
class BlackBullCtrlUnit_Move : public BlackBullCtrlUnit {
  public:
    BlackBullCtrlUnit_Move(BlackBullVarParam *param);
    virtual ~BlackBullCtrlUnit_Move();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBullCtrlUnit_Move, 0x1C);

/* A 12-byte holder of the motion callback that BlackBullCtrlUnit_AdjustNeck and
 * BlackBullCtrlUnit_AdjustEye register with their motion nodes (placeholder name; the original
 * type is unknown). The holder, not a bare boost::function1, follows from the local copies in the
 * shared BlackBull file: its destructor at USA (GUPE8P) 0x802414D4 destroys the function as a
 * member (flag -1), its default constructor at 0x80241858 and its assignment at 0x802416D0 only
 * forward to boost::function1's. The motion callback (fn_80335844) reads the function from the
 * start of the holder. */
struct UnkMotionCallback_802414D4 {
    UnkMotionCallback_802414D4 &operator=(const boost::function1<void, _stMtnCallbackParam &> &f) {
        function = f;
        return *this;
    }

    boost::function1<void, _stMtnCallbackParam &> function;
};
CHECK_SIZEOF(UnkMotionCallback_802414D4, 0xC);

/* Turns matrix so that it faces target, by at most maxAngle (defined with the BlackBull control
 * units; behaviour from its body). */
void fn_80242F0C(Fn8040Matrix34 *matrix, const Fn8040Vector3 &target, float maxAngle);

/* BlackBullCtrlUnit_AdjustNeck (class name from RTTI): turns motion node 0x1392 (the neck,
 * inferred from the class name) towards the variables' field_0x138, at most pi / 6 and less when
 * the target is far, blended in by m_weight, which moves towards 1 at field_0xA0 per unit of time
 * while field_0x171 is set and back towards 0 otherwise (behaviour from the bodies; member names
 * inferred). */
class BlackBullCtrlUnit_AdjustNeck : public BlackBullCtrlUnit, public MotionCallbackContainer {
  public:
    BlackBullCtrlUnit_AdjustNeck(BlackBullVarParam *param);
    virtual ~BlackBullCtrlUnit_AdjustNeck();
    virtual bool Update(float arg);
    virtual void fn_803365D4(_stMtnCallbackParam &param);

    /* 0x10 */ UnkMotionCallback_802414D4 m_callback;
    /* 0x1C */ float m_weight;
};
CHECK_SIZEOF(BlackBullCtrlUnit_AdjustNeck, 0x30);

/* BlackBullCtrlUnit_AdjustEye (class name from RTTI): turns motion node 0x1394 (the eye, inferred
 * from the class name) towards the variables' field_0x138 by at most pi / 3, blended in by
 * m_weight, which moves towards 1 at field_0x9C per unit of time while field_0x170 is set and back
 * towards 0 otherwise (behaviour from the bodies; member names inferred). */
class BlackBullCtrlUnit_AdjustEye : public BlackBullCtrlUnit, public MotionCallbackContainer {
  public:
    BlackBullCtrlUnit_AdjustEye(BlackBullVarParam *param);
    virtual ~BlackBullCtrlUnit_AdjustEye();
    virtual bool Update(float arg);
    virtual void fn_803365D4(_stMtnCallbackParam &param);

    /* 0x10 */ UnkMotionCallback_802414D4 m_callback;
    /* 0x1C */ float m_weight;
};
CHECK_SIZEOF(BlackBullCtrlUnit_AdjustEye, 0x30);

/* BlackBullCtrlUnit_KnockOff (class name from RTTI): pushes the boss along m_velocity, slowing it
 * by the variables' field_0xA8 each update until it stops. When field_0xAC is positive the
 * constructor turns the push by up to that many degrees about the y axis, towards the side of the
 * arena the boss is nearest to (behaviour from the bodies; member names inferred). */
class BlackBullCtrlUnit_KnockOff : public BlackBullCtrlUnit {
  public:
    BlackBullCtrlUnit_KnockOff(BlackBullVarParam *param, const Fn8040Vector3 *velocity);
    virtual ~BlackBullCtrlUnit_KnockOff();
    virtual bool Update(float arg);

    /* 0x0C */ Fn8040Vector3 m_velocity;
};
CHECK_SIZEOF(BlackBullCtrlUnit_KnockOff, 0x28);

class BlackBullCtrlUnit_CheckMotionAttribute : public BlackBullCtrlUnit,
                                               public BossCtrlUnit_CheckMotionAttribute {
  public:
    /* Inline: the copy the linker keeps is at USA (GUPE8P) 0x802328C8. */
    BlackBullCtrlUnit_CheckMotionAttribute(BlackBullVarParam *param)
        : BossCtrlUnit(param), BlackBullCtrlUnit(param), BossCtrlUnit_CheckMotionAttribute(param) {}
    virtual ~BlackBullCtrlUnit_CheckMotionAttribute();
    virtual bool Update(float arg);
    virtual void OnMotionEvent(u16 id, void *payload);
};
CHECK_SIZEOF(BlackBullCtrlUnit_CheckMotionAttribute, 0x24);

#endif
