#ifndef GAME_ENEMY_BKNINJA_H
#define GAME_ENEMY_BKNINJA_H

#include "Game/Enemy/EnemyWalkerCommon.h"
#include "Game/Enemy/AI/BkNinjaAI.h"
#include "Game/Enemy/EnemyTemplate.h"
#include "Game/Enemy/EnemySetData.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class EnemyWeapon;
struct _stMtnCallbackParam;
class Task;
class SetAdapter;

namespace Vehicle {
class TVehicleBase;
} // namespace Vehicle

namespace BkNinja {

/* BkNinja's placement parameters (name inferred): the common enemy entries, then the BK_NINJA
 * table's MoveSpeedRatio to Pos1_DisappearTime entries, named after the table. The constructor
 * stores the table's defaults. */
struct BkNinjaSetData : public EnemySetDataCommon {
    /* Repeats EnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in BkNinja's (see EnemySetData). */
    BkNinjaSetData() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        appearType = 0;
        shootCount = 1;
        attackInterval = 1.0f;
        waitInterval = 1.0f;
        pos0X = 0.0f;
        pos0Y = 0.0f;
        pos0Z = 0.0f;
        pos0AngY = 0.0f;
        pos0WaitType = 0;
        pos0DisappearTime = 0.0f;
        pos1X = 0.0f;
        pos1Y = 0.0f;
        pos1Z = 0.0f;
        pos1AngY = 0.0f;
        pos1WaitType = 0;
        pos1DisappearTime = 0.0f;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* 0x1C */ int appearType; /* 0 to 3 */
    /* 0x20 */ int shootCount;
    /* 0x24 */ float attackInterval;
    /* 0x28 */ float waitInterval;
    /* 0x2C */ float pos0X;
    /* 0x30 */ float pos0Y;
    /* 0x34 */ float pos0Z;
    /* 0x38 */ float pos0AngY;
    /* 0x3C */ int pos0WaitType; /* 0 to 3 */
    /* 0x40 */ float pos0DisappearTime;
    /* 0x44 */ float pos1X;
    /* 0x48 */ float pos1Y;
    /* 0x4C */ float pos1Z;
    /* 0x50 */ float pos1AngY;
    /* 0x54 */ int pos1WaitType; /* 0 to 3 */
    /* 0x58 */ float pos1DisappearTime;
};
CHECK_SIZEOF(BkNinjaSetData, 0x5C);

/* The placement point that the ninja stands at or warps to (names inferred from the parameters'
 * names Pos0_* and Pos1_*). It is an enum because the PS2 release stores it in one byte
 * (SLUS-21261 0x593550), where the GameCube uses four. */
enum WarpPos { POS_0, POS_1 };

/* BkNinja::BkNinja (class name from RTTI, with EnemyWalkerCommon as its only base). It declares
 * no virtual functions of its own: the overrides reached through secondary bases are declared in
 * the order of their entries appended to the primary vtable (0x238-0x29C of the USA (GUPE8P)
 * vtable 0x8055566C). Method names are those of the classes that introduce them. */
class BkNinja : public EnemyWalkerCommon {
  public:
    /* Appear modes of BkNinjaSetData::appearType (names inferred). */
    enum AppearType { APPEAR_STAND = 0, APPEAR_OFFSET = 1, APPEAR_WARP = 2, APPEAR_AIR_SAUCER = 3 };

    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants and not an enum because the original has no branch in the
     * functions that return one of two. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_WAIT_TYPE0 = 1;
    static const int MOTION_WAIT_TYPE1 = 2;
    static const int MOTION_WAIT_TYPE2 = 3;
    static const int MOTION_WAIT_TYPE3 = 4;
    static const int MOTION_MOVE = 5;
    static const int MOTION_FALL = 6;
    static const int MOTION_ATTACK = 7;
    static const int MOTION_DAMAGE_FRONT = 8;
    static const int MOTION_DAMAGE_BACK = 9;
    static const int MOTION_DEAD_FRONT = 10;
    static const int MOTION_DEAD_BACK = 11;

    BkNinja();
    virtual ~BkNinja();
    virtual void UpdateDisplay(float dt);
    virtual void CheckAppearance();
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual ScoreId GetScoreId();
    virtual bool IsInAir();
    virtual bool WasInAir();
    virtual float GetKnockbackThreshold();
    virtual void CreateRender();
    virtual void SetupDisplay();
    virtual void OnMotionEvent(EnemyMotionEventArg &event);
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);
    virtual void PlayAppearEffect();
    virtual const Matrix34 *GetExtraTransform();
    virtual float GetMaxHp() const;
    virtual int GetWaitMotion() const;
    virtual int GetMoveMotion();
    virtual int GetFallMotion();
    virtual int GetCautionMotion() const;
    virtual int GetAttackMotion();
    virtual int GetDamageMotion() const;
    virtual int GetDeadMotion() const;
    virtual float GetGravity() const;
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void LoadSetData(SetAdapter *owner);
    virtual void OnKnockback();
    virtual void OnDeath();
    virtual void UpdateMovement(float deltaTime);

    /* Non-virtual methods and members below have behaviour-inferred names. */
    /* True when the attack motion plays and the control's target position lies
     * inside m_boundary (name inferred). */
    bool IsAttackingTarget();
    /* Disables collision and targeting as the ninja starts to disappear.
     * Plays SE_EN104_NJDISAPPEAR. */
    void StartDisappear();
    /* Shows the ninja with its weapon and vehicle, enables collision and targeting,
     * and plays SE_EN099_NJAPPEAR. */
    void StartAppear();
    /* Leaves the vehicle (StopDriving, ReleaseDriver), forgets it and clears the rotation's x and z
     * (name inferred). */
    void LeaveVehicle();
    /* Finishes the vehicle task and forgets the vehicle (name inferred). */
    void DestroyVehicle();
    /* Returns the wait motion for the current warp point's wait type via s_waitTypeMotions (name
     * inferred). */
    int GetWarpWaitMotion();
    /* Picks a random point on the ground at distance radius around center, pulled inside the move
     * boundary if needed (name inferred); returns the enemy's home after ten misses. */
    Vector3 FindPositionAround(const Vector3 &center, float radius);
    /* Switches to the other placement point (name inferred). */
    void SwitchWarpPos();
    /* Returns the current warp point's disappear time (name inferred). */
    float GetWarpDisappearTime();
    /* Returns the current warp point's Y rotation in radians (name inferred). */
    float GetWarpRotationY() const;
    /* Returns the given warp point's Y rotation in radians (name inferred). */
    float GetWarpRotationY(WarpPos pos) const;
    /* Returns the current warp point's position (name inferred). */
    Vector3 GetWarpPosition() const;
    /* Returns the given warp point's position (name inferred). */
    Vector3 GetWarpPosition(WarpPos pos) const;
    /* Returns the set data's waitInterval (name inferred). Its copy (0x802AEB94 in USA (GUPE8P)) is
     * in BkNinjaAI.cpp, after WaitWarp's Update, the only function that calls it. */
    float GetWaitInterval() const {
        return m_setData.waitInterval;
    }

    /* 0x270 */ BkNinjaSetData m_setData;
    /* 0x2CC */ EnemyWeapon *m_weapon;
    /* 0x2D0 */ WarpPos m_warpPos;
    /* While warping in WaitWarp and MoveDisappear, IsInAir and WasInAir return false
     * and GetGravity returns zero. */
    /* 0x2D4 */ bool m_warping;
    /* The vehicle the enemy rides (set by SetupDisplay for APPEAR_AIR_SAUCER). */
    /* 0x2D8 */ boost::weak_ptr<Vehicle::TVehicleBase> m_vehicle;
    /* 0x2E0 */ bool m_disappearing;
    /* 0x2E4 */ Matrix34 m_disappearMatrix;
    /* 0x314 */ float m_disappearRatio;
    /* Countdown to the next SE_EN105_NJVOICE1, reset to a random 8-12 seconds. */
    /* 0x318 */ float m_voiceTimer;
    /* AimNinjaArm eases the right upper arm towards the target angles, limited to 30 and
     * 10 degrees about x and y respectively. */
    /* 0x31C */ Angle2 m_armAngles;
};
CHECK_SIZEOF_GC(BkNinja, 0x328);

/* BkNinja::BkNinjaTask (class name from RTTI): the BK_NINJA gadget. */
class BkNinjaTask : public EnemyTemplate<BkNinja, BkNinjaAI> {
  public:
    BkNinjaTask(Task *parent, SetAdapter *owner);
    virtual ~BkNinjaTask();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF_GC(BkNinjaTask, 0x3D8);
CHECK_SIZEOF_PS2(BkNinjaTask, 0x4B0);

} // namespace BkNinja

#endif
