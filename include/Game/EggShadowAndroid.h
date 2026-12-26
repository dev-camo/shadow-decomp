#ifndef GAME_EGGSHADOWANDROID_H
#define GAME_EGGSHADOWANDROID_H

#include "Game/Enemy.h"
#include "Game/EggShadowAndroidAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/EnemyWalkerCommon.h"
#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkEnemySetData.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class SetAdapter;

namespace Effect {
namespace System {
class EffectElement;
} // namespace System
} // namespace Effect

namespace Test {
class EffBelt;
} // namespace Test

namespace Weapon {
class LockonTarget;
} // namespace Weapon

namespace EggShadowAndroid {

class Belt;

/* EggShadowAndroid's placement parameters (name inferred): the common enemy entries, then the
 * EGG_SHADOWANDROID table's MoveSpeedRatio, AppearType and OffsetPos entries. The enemy's
 * constructor (USA (GUPE8P) 0x8029D6BC) stores all the defaults itself. */
struct EggShadowAndroidSetData : public UnkEnemySetDataCommon {
    /* Repeats UnkEnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in EggShadowAndroid's (see UnkEnemySetData). */
    EggShadowAndroidSetData() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        appearType = 0;
        offsetX = 0.0f;
        offsetY = 0.0f;
        offsetZ = 0.0f;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* EggShadowAndroid::AppearType (0 STAND, 1 OFFSET, from the table's labels). With OFFSET the
     * placement adds the offset to the start position, and the AI goes home instead of waiting. */
    /* 0x1C */ int appearType;
    /* 0x20 */ float offsetX;
    /* 0x24 */ float offsetY;
    /* 0x28 */ float offsetZ;
};
CHECK_SIZEOF(EggShadowAndroidSetData, 0x2C);

/* EggShadowAndroid::EggShadowAndroid (class name from RTTI, with EnemyWalkerCommon as its only
 * base): the enemy part. Its RTTI base list (USA (GUPE8P) 0x80552E28) places the virtual
 * EnemyReferer at 0x330. Override names are the slot placeholders of the classes that introduce
 * them, declared in the order of their entries appended to the primary vtable. */
class EggShadowAndroid : public EnemyWalkerCommon {
  public:
    /* Appear modes of EggShadowAndroidSetData::appearType (names inferred). */
    enum AppearType { APPEAR_STAND = 0, APPEAR_OFFSET = 1 };

    /* Motion group indices returned by the motion getters and passed to EnemyStatFunc::fn_8017B61C
     * (names inferred; int constants rather than an enum so the ternary returns in
     * EggShadowAndroid stay branchless). Group 13 has no getter or state caller. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_WAIT_ACTION1 = 1;
    static const int MOTION_WAIT_ACTION2 = 2;
    static const int MOTION_MOVE = 3;
    static const int MOTION_FALL = 4;
    static const int MOTION_JUMP_START = 5;
    static const int MOTION_JUMP = 6;
    static const int MOTION_HOMING_JUMP1 = 7;
    static const int MOTION_HOMING_JUMP2 = 8;
    static const int MOTION_HOMING_JUMP3 = 9;
    static const int MOTION_ATTACK = 10;
    static const int MOTION_DAMAGE_FRONT = 11;
    static const int MOTION_DAMAGE_BACK = 12;
    static const int MOTION_DEAD = 14;

    /* Bit indices of m_moveFlags (name inferred; bit 0 is tested in UpdatePosition but never
     * set). */
    enum MoveFlag { MOVE_HOMING = 1 };

    /* Bit indices of m_damageFlags (name inferred). */
    enum DamageFlag { DAMAGE_NO_HOMING = 0 };

    /* Payload word 1 values of motion event 0x5000 kind 2 (names inferred). */
    enum AttackEvent { ATTACK_EVENT_LOCKON = 100, ATTACK_EVENT_SHOOT = 101 };

    EggShadowAndroid();
    virtual ~EggShadowAndroid();
    /* Runs the walker update, records whether status slot 0x24 returns MOTION_JUMP_START through
     * MOTION_HOMING_JUMP3 (m_noGravity), and updates the two effect frames: m_jumpEffectMatrix at
     * model frame 1 offset by (0, 0.12 m, -0.16 m), and m_flightEffectMatrix 5 units ahead of
     * model frame 1 along the velocity and turned along it (RotateY, RotateX). */
    virtual void fn_8019B3A8(float dt);
    /* For APPEAR_OFFSET outside its boundary, passes 1 to status slot 0x3C and 0 to slot 0x30;
     * otherwise 0 and 1. */
    virtual void fn_801A7FA0();
    /* Passes the attack to the status handler when it has one of the bits 0xBF4, or bit 3 while
     * DAMAGE_NO_HOMING is clear; otherwise sets the parameter's field_0x54 to 5. An attack with
     * bit 3 also sets m_hitByHomingAttack. */
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual ScoreId GetScoreId();
    /* Builds the display model from the pack's SHADOW.MTP motion. */
    virtual void fn_801919C0();
    virtual void fn_8019B3A0();
    /* Runs the status handler and clears m_hitByHomingAttack. */
    virtual void fn_801A833C(float dt);
    /* Motion event 0x5000 with kind 2: ATTACK_EVENT_LOCKON prepares a shot (CreateLockonTarget)
     * and steps m_muzzleIndex through 0-7, ATTACK_EVENT_SHOOT fires it (ShootMissile). */
    virtual void fn_8019B408(EnemyMotionEventArg &event);
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual float fn_8019B4E8() const;
    /* Counts m_waitMotionCount down; when it passes 0 it is reset to 2 plus fn_8040EA90(5) (2 to
     * 6, or 7 in the rare case where the random float rounds up to 1.0f) and MOTION_WAIT_ACTION1
     * or MOTION_WAIT_ACTION2 is returned at random, otherwise MOTION_WAIT. */
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8019B4C8();
    virtual int fn_8018019C() const;
    virtual int fn_8017FA78();
    /* MOTION_DAMAGE_FRONT when status slot 0x74 returns 0, MOTION_DAMAGE_BACK otherwise. */
    virtual int fn_8019B4D0() const;
    virtual int fn_80180C58() const;
    /* 0 while m_noGravity is set, EnemyParamCommon's value otherwise. */
    virtual float fn_8019B4E0() const;
    virtual void fn_8019B35C(SetAdapter *owner);
    virtual void fn_8019B360(SetAdapter *owner);

    /* Non-virtual methods and members below have behaviour-inferred names. */
    /* Builds a set of the player's status bits, OnGround from bit 0 and AirAttack from MOVE_HOMING
     * of m_moveFlags, adds (0, -320, 0) to the character info's field_0x24 and passes the position,
     * field_0x18, field_0x24, the up vector (0, 1, 0) and that set to IntegratePlayerMotion, then
     * calls Vector3::Clear on field_0x24 (name inferred). */
    void UpdatePosition();
    /* Returns whether a homing attack hit the android this frame (name inferred). */
    bool IsHitByHomingAttack();
    /* Start and stop effect 0x24 on m_flightEffectMatrix and effect 0x23 on m_jumpEffectMatrix,
     * each testing whether its weak pointer has expired first (names inferred). */
    void StopFlightEffect();
    void StartFlightEffect();
    void StopJumpEffect();
    void StartJumpEffect();
    /* Stops m_beltTask (Belt::Stop) and clears the pointer, when it is set (name inferred). */
    void StopBelt();
    /* When m_beltTask is null, stores in it a new belt built with this enemy (name inferred). */
    void StartBelt();
    /* Fires a shot from model frame (m_muzzleIndex + 1) * 1000 at m_lockonTarget, then releases
     * the target (name and behaviour inferred). */
    void ShootMissile();
    /* Resets m_lockonTarget when it is set (name inferred). */
    void ReleaseLockonTarget();
    /* Stores a new lock-on target in m_lockonTarget and, when the character info that
     * PlayerManager::GetNearestPlayer returns for the position is a Player::PlayerBase with an
     * m_target, aims it at that object's target (name and behaviour inferred). */
    void CreateLockonTarget();

    /* 0x270 */ EggShadowAndroidSetData m_setData;
    /* 0x29C */ unsigned int m_muzzleIndex;
    /* Matching workaround: mutable because the const override fn_8017E14C counts it down (the
     * const of that slot is a placeholder choice shared by every enemy). */
    /* 0x2A0 */ mutable int m_waitMotionCount;
    /* The belt task (StartBelt, StopBelt). Belt::Update can finish the task by itself without
     * clearing this pointer, which StopBelt then still uses (original behaviour). */
    /* 0x2A4 */ Belt *m_beltTask;
    /* 0x2A8 */ bool m_hitByHomingAttack;
    /* MOVE_HOMING is set from the RejectHoming state's Enter to its Exit; UpdatePosition reads
     * bit 0 and MOVE_HOMING. */
    /* 0x2AC */ UnkBitFlags_80014E04 m_moveFlags;
    /* DAMAGE_NO_HOMING is set by the Falling, HomingJump, RejectHoming and Jump states' Enter and
     * cleared by their Exit. */
    /* 0x2B0 */ UnkBitFlags_80014E04 m_damageFlags;
    /* Effect 0x23 on m_jumpEffectMatrix (StartJumpEffect, StopJumpEffect). */
    /* 0x2B4 */ boost::weak_ptr<Effect::System::EffectElement> m_jumpEffect;
    /* Effect 0x24 on m_flightEffectMatrix (StartFlightEffect, StopFlightEffect). */
    /* 0x2BC */ boost::weak_ptr<Effect::System::EffectElement> m_flightEffect;
    /* 0x2C4 */ Matrix34 m_jumpEffectMatrix;
    /* 0x2F4 */ Matrix34 m_flightEffectMatrix;
    /* 0x324 */ bool m_noGravity;
    /* 0x328 */ boost::shared_ptr<Weapon::LockonTarget> m_lockonTarget;
};
CHECK_SIZEOF(EggShadowAndroid, 0x334);

/* EggShadowAndroid::Belt (class name from RTTI; its task name is "Android Belt"): a task that keeps
 * a Test::EffBelt following the enemy's model frame 1 and the enemy's flight effect running. */
class Belt : public Task {
  public:
    Belt(Task *parent, EggShadowAndroid *owner, float width);
    virtual ~Belt();
    /* Adds the owner's model frame 1 as a belt point while the belt task is alive; finishes this
     * task once the belt is gone. */
    virtual void Update(float dt);
    /* Stops the belt and the owner's flight effect (name inferred). */
    void Stop();

    /* 0x28 */ Test::EffBelt *m_belt;
    /* 0x2C */ EggShadowAndroid *m_owner;
};
CHECK_SIZEOF(Belt, 0x30);

/* EggShadowAndroid::EggShadowAndroidTask (class name from RTTI): the EGG_SHADOWANDROID gadget. */
class EggShadowAndroidTask : public EnemyTemplate<EggShadowAndroid, EggShadowAndroidAI> {
  public:
    EggShadowAndroidTask(Task *parent, SetAdapter *owner);
    virtual ~EggShadowAndroidTask();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under task root 14 (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF(EggShadowAndroidTask, 0x3E8);

} // namespace EggShadowAndroid

/* Original address-named accessor (C linkage like Enemy.h's): returns the address of the
 * acceleration of the enemy's character info (fn_8029C750, in the enemy's file). Its body calls the
 * shared pointer's operator->, so it is not expanded at its callers. Its neighbour for the
 * velocity, fn_8028F324, is defined in Enemy.h. */
extern "C" {
Vector3 *fn_8029C750(Enemy *enemy);
}

#endif
