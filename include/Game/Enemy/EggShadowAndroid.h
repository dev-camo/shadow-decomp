#ifndef GAME_ENEMY_EGGSHADOWANDROID_H
#define GAME_ENEMY_EGGSHADOWANDROID_H

#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/AI/EggShadowAndroidAI.h"
#include "Game/Enemy/EnemyTemplate.h"
#include "Game/Enemy/EnemyWalkerCommon.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Enemy/EnemySetData.h"
#include "Game/Math/Geometry.h"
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
struct EggShadowAndroidSetData : public EnemySetDataCommon {
    /* Repeats EnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in EggShadowAndroid's (see EnemySetData). */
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
 * EnemyReferer at 0x330. Override names are those of the classes that introduce them. They are
 * declared in the order of their entries appended to the primary vtable. */
class EggShadowAndroid : public EnemyWalkerCommon {
  public:
    /* Appear modes of EggShadowAndroidSetData::appearType (names inferred). */
    enum AppearType { APPEAR_STAND = 0, APPEAR_OFFSET = 1 };

    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants and not an enum because the original has no branch in the
     * functions that return one of two. Nothing asks for number 13, which plays a motion for
     * guarding. */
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

    /* The parameters of a MOTION_EVENT_ATTRIBUTE of the kind ATTACK (names inferred). */
    enum AttackEvent { ATTACK_EVENT_LOCKON = 100, ATTACK_EVENT_SHOOT = 101 };

    EggShadowAndroid();
    virtual ~EggShadowAndroid();
    /* Runs the walker update and sets m_noGravity for MOTION_JUMP_START through
     * MOTION_HOMING_JUMP3. Updates each effect frame while its effect is alive.
     * m_jumpEffectMatrix follows sh_root with an offset of (0, 0.12 m, -0.16 m).
     * m_flightEffectMatrix is 5 units ahead of sh_root in the direction of travel
     * and faces that direction (RotateY, RotateX). */
    virtual void UpdateDisplay(float dt);
    /* In APPEAR_OFFSET mode, stay hidden until the target is inside the enemy's boundary. */
    virtual void CheckAppearance();
    /* Passes the attack to the status handler, except that body blows, jumps and fire are blocked,
     * and homing attacks too while DAMAGE_NO_HOMING is set. A homing attack also sets
     * m_hitByHomingAttack. */
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual ScoreId GetScoreId();
    /* Builds the display model from the pack's SHADOW.MTP motion. */
    virtual void CreateRender();
    virtual void SetupDisplay();
    /* Runs the status handler and clears m_hitByHomingAttack. */
    virtual void EndStatusUpdate(float dt);
    /* A MOTION_EVENT_ATTRIBUTE of the kind ATTACK: ATTACK_EVENT_LOCKON prepares a shot
     * (CreateLockonTarget) and steps m_muzzleIndex through 0-7, ATTACK_EVENT_SHOOT fires it
     * (ShootMissile). */
    virtual void OnMotionEvent(EnemyMotionEventArg &event);
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);
    virtual float GetMaxHp() const;
    /* Counts m_waitMotionCount down; when it passes 0 it is reset to 2 plus RandomInt(5) (2 to 6,
     * or 7 with the original's RandomInt when its float rounds up to 1.0f) and MOTION_WAIT_ACTION1
     * or MOTION_WAIT_ACTION2 is returned at random, otherwise MOTION_WAIT. */
    virtual int GetWaitMotion() const;
    virtual int GetMoveMotion();
    virtual int GetFallMotion();
    virtual int GetCautionMotion() const;
    virtual int GetAttackMotion();
    /* Selects MOTION_DAMAGE_FRONT for DAMAGE_FRONT and MOTION_DAMAGE_BACK otherwise. */
    virtual int GetDamageMotion() const;
    virtual int GetDeadMotion() const;
    /* 0 while m_noGravity is set, EnemyParamCommon's value otherwise. */
    virtual float GetGravity() const;
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void LoadSetData(SetAdapter *owner);

    /* Non-virtual methods and members below have behaviour-inferred names. */
    /* Builds a set of the player's status bits, OnGround from bit 0 and AirAttack from MOVE_HOMING
     * of m_moveFlags, adds (0, -320, 0) to the character info's acceleration and passes the
     * position, the velocity, the acceleration, the up vector (0, 1, 0) and that set to
     * IntegratePlayerMotion, then clears the acceleration (name inferred). */
    void UpdatePosition();
    /* Returns whether a homing attack hit the android this frame (name inferred). */
    bool IsHitByHomingAttack();
    /* Start and stop COMMON_EFFECT_JUMP_BALL_B on m_flightEffectMatrix and
     * COMMON_EFFECT_JUMP_BALL_A on m_jumpEffectMatrix, each testing whether its weak pointer has
     * expired first (names inferred). */
    void StopFlightEffect();
    void StartFlightEffect();
    void StopJumpEffect();
    void StartJumpEffect();
    /* Stops m_beltTask (Belt::Stop) and clears the pointer, when it is set (name inferred). */
    void StopBelt();
    /* When m_beltTask is null, stores in it a new belt built with this enemy (name inferred). */
    void StartBelt();
    /* Fires from the muzzle selected by m_muzzleIndex at m_lockonTarget, then releases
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
    /* Matching workaround: mutable because the const override GetWaitMotion counts it down (the
     * const of that slot is a placeholder choice shared by every enemy). */
    /* 0x2A0 */ mutable int m_waitMotionCount;
    /* The belt task (StartBelt, StopBelt). Belt::Update can finish the task by itself without
     * clearing this pointer, which StopBelt then still uses (original behaviour). */
    /* 0x2A4 */ Belt *m_beltTask;
    /* 0x2A8 */ bool m_hitByHomingAttack;
    /* MOVE_HOMING is set from the RejectHoming state's Enter to its Exit; UpdatePosition reads
     * bit 0 and MOVE_HOMING. */
    /* 0x2AC */ BitSet32 m_moveFlags;
    /* DAMAGE_NO_HOMING is set by the Falling, HomingJump, RejectHoming and Jump states' Enter and
     * cleared by their Exit. */
    /* 0x2B0 */ BitSet32 m_damageFlags;
    /* COMMON_EFFECT_JUMP_BALL_A on m_jumpEffectMatrix (StartJumpEffect, StopJumpEffect). */
    /* 0x2B4 */ boost::weak_ptr<Effect::System::EffectElement> m_jumpEffect;
    /* COMMON_EFFECT_JUMP_BALL_B on m_flightEffectMatrix (StartFlightEffect, StopFlightEffect). */
    /* 0x2BC */ boost::weak_ptr<Effect::System::EffectElement> m_flightEffect;
    /* 0x2C4 */ Matrix34 m_jumpEffectMatrix;
    /* 0x2F4 */ Matrix34 m_flightEffectMatrix;
    /* 0x324 */ bool m_noGravity;
    /* 0x328 */ boost::shared_ptr<Weapon::LockonTarget> m_lockonTarget;
};
CHECK_SIZEOF_GC(EggShadowAndroid, 0x334);

/* EggShadowAndroid::Belt (class name from RTTI; its task name is "Android Belt"): a task that keeps
 * a Test::EffBelt following the enemy's sh_root node and the enemy's flight effect running. */
class Belt : public Task {
  public:
    Belt(Task *parent, EggShadowAndroid *owner, float width);
    virtual ~Belt();
    /* Adds the position of sh_root to the belt while it is alive. Finishes the task once
     * the belt is gone. */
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
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF_GC(EggShadowAndroidTask, 0x3E8);
CHECK_SIZEOF_PS2(EggShadowAndroidTask, 0x4D0);

} // namespace EggShadowAndroid

#endif
