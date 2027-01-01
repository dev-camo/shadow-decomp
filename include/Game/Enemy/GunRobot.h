#ifndef GAME_ENEMY_GUNROBOT_H
#define GAME_ENEMY_GUNROBOT_H

// Before EnemyTemplate.h, for the original's function order (see WaitActParam).
#include "Game/Player/WaitActParam.h"

#include "Game/Enemy/EnemyWalker.h"
#include "Game/Enemy/AI/GunRobotAI.h"
#include "Game/Enemy/EnemyTemplate.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Enemy/EnemyWeapon.h"
#include "Game/Enemy/EnemySetData.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Task;
class SetAdapter;

/* GunRobot's placement parameters (name inferred), in the order of the GUN_ROBOT table.
 * Pos0 is the placement point itself, so it has no coordinates. GunRobot's constructor
 * (0x8019625C) stores every default itself (see EnemySetData). */
struct GunRobotSetData : public EnemySetDataCommon {
    GunRobotSetData() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        appearType = 0;
        weaponType = 0;
        bodyType = 0;
        offsetX = 0.0f;
        offsetY = 0.0f;
        offsetZ = 0.0f;
        waitActMoveType = 0;
        pos0ActionTime = 3.0f;
        pos0ActionType = 0;
        pos0MoveSpeedRatio = 1.0f;
        pos1.x = 0.0f;
        pos1.z = 0.0f;
        pos1.actionTime = 3.0f;
        pos1.actionType = 0;
        pos1.moveSpeedRatio = 1.0f;
        pos2.x = 0.0f;
        pos2.z = 0.0f;
        pos2.actionTime = 3.0f;
        pos2.actionType = 0;
        pos2.moveSpeedRatio = 1.0f;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* 0x1C */ int appearType;
    // GunRobot::WeaponType and GunRobot::BodyType are stored as words in the placement.
    /* 0x20 */ int weaponType;
    /* 0x24 */ int bodyType;
    // OffsetPos_X/Y/Z: added to the position when AppearType is not 0.
    /* 0x28 */ float offsetX;
    /* 0x2C */ float offsetY;
    /* 0x30 */ float offsetZ;
    /* 0x34 */ int waitActMoveType;
    /* 0x38 */ float pos0ActionTime;
    /* 0x3C */ int pos0ActionType;
    /* 0x40 */ float pos0MoveSpeedRatio;
    /* 0x44 */ WaitActPoint pos1;
    /* 0x58 */ WaitActPoint pos2;
};
CHECK_SIZEOF(GunRobotSetData, 0x6C);

/* Original RTTI name; GunRobotAI's constructor casts the enemy's display component to it. The
 * overrides reached through secondary bases are declared in the order of their entries appended to
 * the primary vtable (0x258-0x2A0 of the USA vtable 0x8053801C); each entry is identified by the
 * adjustment thunk in the secondary vtables that branches to the same function. The wait and
 * dash methods override EnemyWalker's slots. */
class GunRobot : public EnemyWalker {
  public:
    // Inferred from the AppearType labels in GUN_ROBOT. The fourth label is "XXX".
    enum AppearType { APPEAR_WAIT_ACT = 0, APPEAR_OFFSET = 1, APPEAR_WARP = 2, APPEAR_XXX = 3 };

    /* Inferred from the weapon and body labels in GUN_ROBOT. */
    enum WeaponType {
        WEAPON_AUTORIFLE = 0,
        WEAPON_AIRCRAFTRIFLE = 1,
        WEAPON_BAZOOKA = 2,
        WEAPON_ROCKET4 = 3,
        WEAPON_ROCKET8 = 4,
        WEAPON_LASERRIFLE = 5
    };
    enum BodyType { BODY_TYPE_A = 0, BODY_TYPE_B = 1 };

    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants like those of the other enemies. The motions with GUN in
     * their names are for the rifles, those with LAUNCHER for the bazooka and the rocket launchers.
     * Nothing asks for number 6, the motion for hiding. */
    static const int MOTION_MOVE = 0;
    static const int MOTION_FALL = 1;
    static const int MOTION_WAIT_GUN = 2;
    static const int MOTION_WAIT_LAUNCHER = 3;
    static const int MOTION_GUN_ATTACK = 4;
    static const int MOTION_LAUNCHER_ATTACK = 5;
    static const int MOTION_DAMAGE = 7;

    GunRobot();
    virtual ~GunRobot();
    virtual void UpdateDisplay(float dt);
    virtual float GetWaitActMoveSpeedRatio(WaitActPointIndex index);
    virtual int GetWaitActType(WaitActPointIndex index);
    virtual float GetWaitActTime(WaitActPointIndex index);
    virtual Vector3 GetWaitActPosition(WaitActPointIndex index) const;
    virtual float GetRandomMoveRange() const;
    virtual int GetWaitActMotion(WaitActPointIndex index);
    virtual WaitActMoveType GetWaitActMoveType();
    virtual int GetDashMotion() const;
    virtual ScoreId GetScoreId();
    virtual bool ShouldTurnOnDamage();
    virtual void OnDeath();
    virtual void CreateRender();
    virtual void SetupDisplay();
    virtual void PlayDeathEffect();
    virtual void OnMotionEvent(EnemyMotionEventArg &event);
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);
    virtual float GetMaxHp() const;
    virtual int GetWaitMotion() const;
    virtual int GetMoveMotion();
    virtual int GetFallMotion();
    virtual int GetCautionMotion() const;
    virtual int GetAttackMotion();
    virtual int GetDamageMotion() const;
    virtual int GetDeadMotion() const;
    virtual void LoadSetData(SetAdapter *owner);
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void CheckAppearance();

    AppearType GetAppearType();
    /* Matching workaround: this inline getter is inferred. The PS2 release (SLUS-21261)
     * reads a byte for SetupDisplay, GetCautionMotion and GetAttackMotion (0x480818, 0x4802F0,
     * 0x4802A0), but a word for GetWaitMotion and ResetFromSetData (0x480360, 0x480D14).
     * In USA (GUPE8P), SetupDisplay loads the weapon type at 0x80195AE0 before building the
     * first EnemyWeapon argument at 0x80195AEC. Reading the field directly moves the load
     * after those calls, as in ResetFromSetData (0x80196018).
     * Revisit if a build retains the getter. */
    WeaponType GetWeaponType() const {
        return static_cast<WeaponType>(m_setData.weaponType);
    }
    // True while the current motion is the attack motion and the control's target position lies
    // inside the search cylinder (name inferred).
    bool IsAttackingTarget();

    /* 0x270 */ GunRobotSetData m_setData;
    /* 0x2DC */ EnemyWeapon *m_weapon;
    /* 0x2E0 */ float m_appearDelay;
    /* 0x2E4 */ bool m_appearEffectPlayed;
    /* 0x2E5 */ bool m_dashEffectRequested;
    // Left arm pitch (x) and yaw (y) in AimRobotArm (name inferred).
    /* 0x2E8 */ Angle2 m_armAngles;
    /* 0x2F0 */ boost::weak_ptr<Effect::System::EffectElement> m_dashEffect;
    // The shared EnemyReferer base follows at 0x2F8 (type record base list 0x8052FB68, USA).
};
CHECK_SIZEOF_GC(GunRobot, 0x2FC);

/* Original RTTI name: the GUN_ROBOT gadget. */
class GunRobotTask : public EnemyTemplate<GunRobot, GunRobotAI> {
  public:
    GunRobotTask(Task *parent, SetAdapter *owner);
    virtual ~GunRobotTask();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF_GC(GunRobotTask, 0x3B0);
CHECK_SIZEOF_PS2(GunRobotTask, 0x480);

#endif
