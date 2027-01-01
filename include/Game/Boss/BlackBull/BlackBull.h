#ifndef GAME_BOSS_BLACKBULL_BLACKBULL_H
#define GAME_BOSS_BLACKBULL_BLACKBULL_H

#include "Game/Boss/BlackBull/BlackBull0412CtrlUnit.h"
#include "Game/Boss/AttackCallbackContainer.h"
#include "Game/System/Callback.h"
#include "Game/Boss/MotionCallbackContainer.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* BlackBullCtrlUnit_Dizzy (class name from RTTI): counts m_time down from m_params.dizzyDuration
 * while lowering the boss at m_rate = dizzyDropHeight / dizzyDuration per second; each Update
 * applies the full step before setting m_dizzyFinished when m_time < 0 or m_comboDamage >
 * maxComboDamage (behaviour inferred). */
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
 * collision object with one at the variables' m_playerPosition while that point is inside the wall
 * (within 100 across, within m_params.fireWaveHalfHeight in height, and z in (-60,
 * fireWaveThickness - 60)); it ends more than sqrt(1280000) from the origin (behaviour from the
 * bodies; member names inferred). */
class BlackBullCtrlUnit_WallFire : public BlackBullCtrlUnit, public AttackCallbackContainer {
  public:
    BlackBullCtrlUnit_WallFire(BlackBullVarParam *param, const Vector3 *position,
                               const Vector3 *velocity);
    virtual ~BlackBullCtrlUnit_WallFire();
    virtual bool Update(float arg);
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x10 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x18 */ Vector3 m_position;
    /* 0x24 */ Vector3 m_start;
    /* 0x30 */ Vector3 m_velocity;
    /* 0x3C */ float m_yaw;
    /* 0x40 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
};
CHECK_SIZEOF_GC(BlackBullCtrlUnit_WallFire, 0x58);
CHECK_SIZEOF_PS2(BlackBullCtrlUnit_WallFire, 0x70);

/* BlackBullCtrlUnit_WaveRingFire (class name from RTTI): a ring of fire that grows from m_center by
 * m_growth per unit of time, with an effect drawn through m_matrix. While the variables'
 * m_playerPosition is at the ring's edge (within m_params.fireWaveThickness inside 120 times the
 * scale, and within m_params.fireWaveHalfHeight of its height) it has an attacking collision object
 * there. It ends when the ring's radius passes m_params.fireWaveMaxRadius, then sends two walls of
 * fire across the arena if m_spawnWalls is set (behaviour from the bodies; member names
 * inferred). */
class BlackBullCtrlUnit_WaveRingFire : public BlackBullCtrlUnit, public AttackCallbackContainer {
  public:
    BlackBullCtrlUnit_WaveRingFire(BlackBullVarParam *param, const Vector3 *center, int spawnWalls);
    virtual ~BlackBullCtrlUnit_WaveRingFire();
    virtual bool Update(float arg);
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x10 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x18 */ Matrix34 m_matrix;
    /* 0x48 */ Vector3 m_center;
    /* 0x54 */ float m_scale;
    /* 0x58 */ float m_growth;
    /* 0x5C */ int m_spawnWalls;
    /* 0x60 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
};
CHECK_SIZEOF_GC(BlackBullCtrlUnit_WaveRingFire, 0x78);
CHECK_SIZEOF_PS2(BlackBullCtrlUnit_WaveRingFire, 0xA0);

/* BlackBullCtrlUnit_FireExplosion (class name from RTTI): an explosion at m_center with an effect
 * scaled to m_maxRadius / 50. After 0.167 its radius jumps from -1 to m_maxRadius; while the
 * variables' m_playerPosition is within that radius it has an attacking collision object there. It
 * ends after 0.5 (behaviour from the bodies; member names inferred). */
class BlackBullCtrlUnit_FireExplosion : public BlackBullCtrlUnit, public AttackCallbackContainer {
  public:
    BlackBullCtrlUnit_FireExplosion(BlackBullVarParam *param, const Vector3 *center,
                                    float maxRadius);
    virtual ~BlackBullCtrlUnit_FireExplosion();
    virtual bool Update(float arg);
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x10 */ float m_radius;
    /* 0x14 */ float m_maxRadius;
    /* 0x18 */ float m_time;
    /* 0x1C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x24 */ Vector3 m_center;
    /* 0x30 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
};
CHECK_SIZEOF_GC(BlackBullCtrlUnit_FireExplosion, 0x48);
CHECK_SIZEOF_PS2(BlackBullCtrlUnit_FireExplosion, 0x60);

/* BlackBullCtrlUnit_FireBall (class name from RTTI): a fireball of radius m_radius that flies from
 * m_start along m_velocity with an attacking collision object at m_position. When it hits the
 * ground it leaves a fire explosion (KIND_EXPLOSION) or a wave ring of fire without
 * (KIND_WAVE_RING) or with (KIND_WAVE_RING_WALLS) walls; it also ends
 * m_blackBullParam->m_params.fireBallMaxDistance from where it started (behaviour from the bodies;
 * member names inferred). */
class BlackBullCtrlUnit_FireBall : public BlackBullCtrlUnit, public AttackCallbackContainer {
  public:
    /* Impact payload selected by m_kind (names inferred from Update; m_kind is a 4-byte word in
     * the PS2 release SLUS-21261 at 0x50A714 and 0x50AB70). */
    enum Kind { KIND_EXPLOSION = 0, KIND_WAVE_RING = 1, KIND_WAVE_RING_WALLS = 2 };

    BlackBullCtrlUnit_FireBall(BlackBullVarParam *param, const Vector3 *position,
                               const Vector3 *velocity, int kind);
    virtual ~BlackBullCtrlUnit_FireBall();
    virtual bool Update(float arg);
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x10 */ float m_radius;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ int m_kind;
    /* 0x1C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x24 */ Vector3 m_velocity;
    /* 0x30 */ Vector3 m_start;
    /* 0x3C */ Vector3 m_position;
    /* 0x48 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
};
CHECK_SIZEOF_GC(BlackBullCtrlUnit_FireBall, 0x60);
CHECK_SIZEOF_PS2(BlackBullCtrlUnit_FireBall, 0x80);

/* BlackBullCtrlUnit_AttackCallback (class name from RTTI): the base of the units that take the hits
 * on one of the boss's collision objects. Its constructor installs OnHitBefore and OnDamage of this
 * unit on the attack object of collision object number index of the variables' m_charaColli. The
 * destructor and Update are inline; the copies the linker keeps are at USA (GUPE8P) 0x80232AB0
 * (destructor) and 0x80233580 (Update). */
class BlackBullCtrlUnit_AttackCallback : public BlackBullCtrlUnit, public AttackCallbackContainer {
  public:
    BlackBullCtrlUnit_AttackCallback(BlackBullVarParam *param, int index);
    virtual ~BlackBullCtrlUnit_AttackCallback() {}
    virtual bool Update(float arg) {
        return false;
    }
};
CHECK_SIZEOF(BlackBullCtrlUnit_AttackCallback, 0x20);

/* The hit units of the boss's body, eye and other collision objects (class names from RTTI). Their
 * constructors are inline (the copies the linker keeps are at USA (GUPE8P) 0x80232BD8, 0x80232B48
 * and 0x80232A20); their destructors are implicit. A hit while the variables' m_invincible is set
 * is blocked. The body and other collision objects only show the damage effect; the eye takes the
 * damage (behaviour from the bodies). */
class BlackBullCtrlUnit_AttackCallbackBody : public BlackBullCtrlUnit_AttackCallback {
  public:
    BlackBullCtrlUnit_AttackCallbackBody(BlackBullVarParam *param, int index)
        : BossCtrlUnit(param), BlackBullCtrlUnit_AttackCallback(param, index) {}
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(BlackBullCtrlUnit_AttackCallbackBody, 0x20);

class BlackBullCtrlUnit_AttackCallbackEye : public BlackBullCtrlUnit_AttackCallback {
  public:
    BlackBullCtrlUnit_AttackCallbackEye(BlackBullVarParam *param, int index)
        : BossCtrlUnit(param), BlackBullCtrlUnit_AttackCallback(param, index) {}
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(BlackBullCtrlUnit_AttackCallbackEye, 0x20);

class BlackBullCtrlUnit_AttackCallbackOther : public BlackBullCtrlUnit_AttackCallback {
  public:
    BlackBullCtrlUnit_AttackCallbackOther(BlackBullVarParam *param, int index)
        : BossCtrlUnit(param), BlackBullCtrlUnit_AttackCallback(param, index) {}
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
};
CHECK_SIZEOF(BlackBullCtrlUnit_AttackCallbackOther, 0x20);

/* BlackBullCtrlUnit_GetStatus (class name from RTTI): copies the player's position to
 * m_playerPosition and, unless m_targetLocked is set, to m_targetPosition, which follows the player
 * at most m_params.targetFollowSpeed per unit of time (m_previousTargetPosition keeps the previous
 * target). It stores whether the player grinds or stands on the ground (IsPlayerGrinding,
 * IsPlayerOnGround) in m_playerGrinding and m_playerOnGround, the flat distance to the target in
 * m_targetDistance, and the yaws of the target from the origin, of the target from the boss, and of
 * the boss from the origin in m_targetOrbitAngle, m_targetAngle, and m_orbitAngle (behaviour from
 * the body). */
class BlackBullCtrlUnit_GetStatus : public BlackBullCtrlUnit {
  public:
    BlackBullCtrlUnit_GetStatus(BlackBullVarParam *param);
    virtual ~BlackBullCtrlUnit_GetStatus();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBullCtrlUnit_GetStatus, 0x1C);

/* BlackBullCtrlUnit_Move (class name from RTTI): unless m_moveStopped is set, pulls the boss toward
 * m_goalPosition like a damped spring (stiffness m_params.moveSpring, damping m_params.moveDrag,
 * velocity m_velocity) and, unless m_turnStopped is set, turns it the same way toward m_targetAngle
 * (stiffness m_params.turnSpring, damping m_params.turnDrag, turn rate m_turnSpeed). Moving with
 * m_faceVelocity set and further than m_params.arrivalDistance away, it faces where it moves
 * instead. It stores the distance in m_goalDistance and the yaw still to turn, in -pi..pi, in
 * m_remainingTurn (behaviour from the body). */
class BlackBullCtrlUnit_Move : public BlackBullCtrlUnit {
  public:
    BlackBullCtrlUnit_Move(BlackBullVarParam *param);
    virtual ~BlackBullCtrlUnit_Move();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBullCtrlUnit_Move, 0x1C);

/* Turns matrix toward target in local space using fabs(z) as depth (so targets behind matrix are
 * treated like those in front), limiting the local x/y slope vector length to tan(maxAngle), then
 * applying separate X and Y rotations atan(y) and atan(-x) (returns without rotating when fabs(z)
 * and the x/y length are both under 0.0001). Single-axis turns stay within maxAngle, while
 * diagonal turns can exceed it (defined with the BlackBull control units; behaviour from its body;
 * name inferred). */
void TurnMatrixTowardTarget(Matrix34 *matrix, const Vector3 &target, float maxAngle);

/* BlackBullCtrlUnit_AdjustNeck (class name from RTTI): turns motion node 0x1392 (the neck, inferred
 * from the class name) toward m_targetPosition, at most pi / 6 and less when the target is far,
 * blended in by m_weight, which moves toward 1 at m_params.neckTrackBlendRate per unit of time
 * while m_neckTrackEnabled is set and back toward 0 otherwise (behaviour from the bodies; member
 * names inferred). */
class BlackBullCtrlUnit_AdjustNeck : public BlackBullCtrlUnit, public MotionCallbackContainer {
  public:
    BlackBullCtrlUnit_AdjustNeck(BlackBullVarParam *param);
    virtual ~BlackBullCtrlUnit_AdjustNeck();
    virtual bool Update(float arg);
    virtual void OnMotionCallback(_stMtnCallbackParam &param);

    /* 0x10 */ CallbackSlot<void, _stMtnCallbackParam &> m_callback;
    /* 0x1C */ float m_weight;
};
CHECK_SIZEOF(BlackBullCtrlUnit_AdjustNeck, 0x30);

/* BlackBullCtrlUnit_AdjustEye (class name from RTTI): turns motion node 0x1394 (the eye, inferred
 * from the class name) toward m_targetPosition by at most pi / 3, blended in by m_weight, which
 * moves toward 1 at m_params.eyeTrackBlendRate per unit of time while m_eyeTrackEnabled is set and
 * back toward 0 otherwise (behaviour from the bodies; member names inferred). */
class BlackBullCtrlUnit_AdjustEye : public BlackBullCtrlUnit, public MotionCallbackContainer {
  public:
    BlackBullCtrlUnit_AdjustEye(BlackBullVarParam *param);
    virtual ~BlackBullCtrlUnit_AdjustEye();
    virtual bool Update(float arg);
    virtual void OnMotionCallback(_stMtnCallbackParam &param);

    /* 0x10 */ CallbackSlot<void, _stMtnCallbackParam &> m_callback;
    /* 0x1C */ float m_weight;
};
CHECK_SIZEOF(BlackBullCtrlUnit_AdjustEye, 0x30);

/* BlackBullCtrlUnit_KnockOff (class name from RTTI): pushes the boss along m_velocity, slowing it
 * by m_params.knockOffDecel each update until it stops. When m_params.knockOffDeflectAngle is
 * positive the constructor turns the push by up to that many degrees about the y axis, toward the
 * side of the arena the boss is nearest to (behaviour from the bodies; member names inferred). */
class BlackBullCtrlUnit_KnockOff : public BlackBullCtrlUnit {
  public:
    BlackBullCtrlUnit_KnockOff(BlackBullVarParam *param, const Vector3 *velocity);
    virtual ~BlackBullCtrlUnit_KnockOff();
    virtual bool Update(float arg);

    /* 0x0C */ Vector3 m_velocity;
};
CHECK_SIZEOF_GC(BlackBullCtrlUnit_KnockOff, 0x28);
CHECK_SIZEOF_PS2(BlackBullCtrlUnit_KnockOff, 0x30);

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
