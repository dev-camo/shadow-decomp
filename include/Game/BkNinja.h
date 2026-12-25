#ifndef GAME_BKNINJA_H
#define GAME_BKNINJA_H

#include "Game/EnemyWalkerCommon.h"
#include "Game/BkNinjaAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/UnkEnemySetData.h"
#include "Game/fn_8040_vector_types.h"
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
struct BkNinjaSetData : public UnkEnemySetDataCommon {
    /* Repeats UnkEnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in BkNinja's (see UnkEnemySetData). */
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
 * vtable 0x8055566C). Method names are the slot placeholders of the classes that introduce them. */
class BkNinja : public EnemyWalkerCommon {
  public:
    /* Appear modes of BkNinjaSetData::appearType (names inferred). */
    enum AppearType {
        APPEAR_STAND = 0,
        APPEAR_OFFSET = 1,
        APPEAR_WARP = 2,
        APPEAR_AIR_SAUCER = 3,
    };

    /* Motion group indices returned by the motion getters and passed to EnemyStatFunc::fn_8017B61C
     * (names inferred; int constants rather than an enum so the ternary returns in BkNinja stay
     * branchless). */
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
    virtual void fn_8019B3A8(float dt);
    virtual void fn_801A7FA0();
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual int fn_80191A58();
    virtual unsigned char fn_8017B748();
    virtual unsigned char fn_8017B770();
    virtual float fn_8017B8D4();
    virtual void fn_801919C0();
    virtual void fn_8019B3A0();
    virtual void fn_8019B408(EnemyMotionEventArg &event);
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual void fn_801812C8();
    virtual const Matrix34 *fn_8019B3AC();
    virtual float fn_8019B4E8() const;
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8019B4C8();
    virtual int fn_8018019C() const;
    virtual int fn_8017FA78();
    virtual int fn_8019B4D0() const;
    virtual int fn_80180C58() const;
    virtual float fn_8019B4E0() const;
    virtual void fn_8019B35C(SetAdapter *owner);
    virtual void fn_8019B360(SetAdapter *owner);
    virtual void fn_801A84D4();
    virtual void fn_801A84DC();
    virtual void fn_8019B43C(float deltaTime);

    /* Non-virtual methods and members below have behaviour-inferred names. */
    /* True when the attack motion plays and the control's target position (fn_8017C3C8) lies
     * inside m_boundary (name inferred). */
    bool IsAttackingTarget();
    /* Starts squeezing the ninja out of sight, disables collision and targets (fn_801A7F64), and
     * plays sound 0x6068 (name inferred). */
    void StartDisappear();
    /* Shows the ninja with its weapon and vehicle, enables collision and targets (fn_801A7F64),
     * and plays sound 0x6063 (name inferred). */
    void StartAppear();
    /* Leaves the vehicle: tells it the rider is gone (fn_801B6718), forgets it and clears the
     * rotation's x and z (name inferred). */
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
    /* Returns the set data's waitInterval (name inferred). Defined in BkNinjaAI's file, where
     * WaitWarp's Update calls it (0x802AEB94 in USA (GUPE8P)). */
    float GetWaitInterval();

    /* 0x270 */ BkNinjaSetData m_setData;
    /* 0x2CC */ EnemyWeapon *m_weapon;
    /* 0x2D0 */ WarpPos m_warpPos;
    /* Set during WaitWarp and MoveDisappear; fn_8017B748, fn_8017B770 and fn_8019B4E0 return 0
     * while it is set. */
    /* 0x2D4 */ bool m_warping;
    /* The vehicle the enemy rides (set by fn_8019B3A0 for APPEAR_AIR_SAUCER). */
    /* 0x2D8 */ boost::weak_ptr<Vehicle::TVehicleBase> m_vehicle;
    /* 0x2E0 */ bool m_disappearing;
    /* 0x2E4 */ Matrix34 m_disappearMatrix;
    /* 0x314 */ float m_disappearRatio;
    /* Countdown to the next voice sound (0x6069), reset to a random 8-12 seconds. */
    /* 0x318 */ float m_voiceTimer;
    /* Turn angles of motion node 21 (the weapon arm, whose hand at node 24 holds m_weapon), eased
     * towards the target (clamped to 30 and 10 degrees) by AimNinjaArm. */
    /* 0x31C */ Vector2 m_armAngles;
};
CHECK_SIZEOF(BkNinja, 0x328);

/* BkNinja::BkNinjaTask (class name from RTTI): the BK_NINJA gadget. */
class BkNinjaTask : public EnemyTemplate<BkNinja, BkNinjaAI> {
  public:
    BkNinjaTask(Task *parent, SetAdapter *owner);
    virtual ~BkNinjaTask();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under task root 14 (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF(BkNinjaTask, 0x3D8);

} // namespace BkNinja

#endif
