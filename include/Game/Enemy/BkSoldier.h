#ifndef GAME_ENEMY_BKSOLDIER_H
#define GAME_ENEMY_BKSOLDIER_H

#include "Game/Enemy/AI/BkSoldierAI.h"
#include "Game/Enemy/EnemyTemplate.h"
#include "Game/Enemy/GunSoldierStateData.h"
#include "Game/Enemy/SoldierCommonBase.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class EnemyShield;
class EnemyWeapon;

namespace Vehicle {
class TVehicleBase;
} // namespace Vehicle

/* BK_SOLDIER's placement record (name inferred) extends SoldierSetData with
 * RideAirSaucer, the last entry of the enemy's parameter table (USA string table 0x804C8A8C on). */
struct BkSoldierSetData : public SoldierSetData {
    BkSoldierSetData() : rideAirSaucer(0) {}

    /* 0x5C */ int rideAirSaucer;
};
CHECK_SIZEOF(BkSoldierSetData, 0x60);

/* Original RTTI name. Its RTTI base list (0x8052DB18, USA) follows SoldierCommonBase and puts the
 * EnemyReferer virtual base at 0x37C. */
class BkSoldierBase : public SoldierCommonBase {
  public:
    /* Inferred from the WeaponType, AppearType and WaitType labels in BK_SOLDIER. */
    enum WeaponType {
        WEAPON_NONE = 0,
        WEAPON_BLACK_SWORD = 1,
        WEAPON_LIGHT_SHOT = 2,
        WEAPON_FLASH_SHOT = 3,
        WEAPON_BLACK_BARREL = 4,
        WEAPON_SPLITTER = 5,
        WEAPON_VACUUM_POD = 6,
        WEAPON_HEAVY_SHOT = 7,
        WEAPON_RING_SHOT = 8
    };
    enum AppearType {
        APPEAR_STAND = 0,
        APPEAR_LINEAR_MOVE = 1,
        APPEAR_TRIANGLE_MOVE = 2,
        APPEAR_RANDOM_MOVE = 3,
        APPEAR_OFFSET = 4,
        APPEAR_WARP = 5
    };
    enum WaitType { WAIT_ATTACK = 0, WAIT_HIDE = 1, WAIT_KAMAE = 2 };

    /* BKSOLDIER.MTP calls the unarmed attacks shotgrapplea and shotgrappleb. The enum
     * is inferred. PS2 (SLUS-21261, 0x379BF4) reads a byte where USA (0x8018D7E8)
     * and the North American Xbox release (0x13AC7A) read a word. */
    enum Grapple { GRAPPLE_A, GRAPPLE_B };

    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants and not an enum because the original has no branch in the
     * functions that return one of two. The motions with GUN in their names are for every weapon
     * but the black sword, those with SHIELD for such a weapon and a shield. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_WAIT_GUN = 1;
    static const int MOTION_WAIT_SHIELD = 2;
    static const int MOTION_MOVE = 3;
    static const int MOTION_MOVE_GUN = 4;
    static const int MOTION_MOVE_SHIELD = 5;
    static const int MOTION_DAMAGE_FRONT = 6;
    static const int MOTION_DAMAGE_BACK = 7;
    static const int MOTION_FALL = 8;
    static const int MOTION_GRAPPLE_A = 9;
    static const int MOTION_GRAPPLE_B = 10;
    static const int MOTION_SWORD_ATTACK = 11;
    static const int MOTION_GUN_ATTACK = 12;
    static const int MOTION_VACUUM_ATTACK = 13;
    static const int MOTION_GUARD = 14;
    static const int MOTION_HIDE = 15;
    static const int MOTION_DEAD_FRONT = 16;
    static const int MOTION_DEAD_BACK = 17;

    BkSoldierBase();
    /* Release a live shield before the owner goes away. The destructor also deletes the
     * weapon and removes the right upper arm callback if the motion exists.
     * In USA (GUPE8P), vtable slot 0x08 points to 0x8018E658. */
    virtual ~BkSoldierBase();
    virtual int GetWaitActMotion(WaitActPointIndex index);
    virtual WaitActMoveType GetWaitActMoveType();
    virtual void UpdateDisplay(float dt);
    /* EnemyStatusCommon's slot; the body is at 0x8018E640 (USA). */
    virtual ScoreId GetScoreId();
    /* EnemyStatusCommon's slots; the bodies are at 0x8018E0C4, 0x8018D468 and 0x8018CFEC (USA).
     * Overriding them adds entries to this class's primary vtable, after GetScoreId's. */
    virtual void CheckAppearance();
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual void OnDeath();
    /* EnemyStatusCommon's slot 0xC0; the body is at 0x8018CFAC (USA). */
    virtual void OnKnockback();
    /* EnemyDispCommon's slot; the body is at 0x8018E008 (USA). */
    virtual void CreateRender();
    virtual void SetupDisplay();
    virtual void OnMotionEvent(EnemyMotionEventArg &event);
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);
    virtual int GetWaitMotion() const;    // body at 0x8018D8B4 (USA)
    virtual int GetMoveMotion();          // body at 0x8018D848 (USA)
    virtual int GetFallMotion();          // body at 0x8018D840 (USA)
    virtual int GetCautionMotion() const; // body at 0x8018D80C (USA)
    virtual int GetAttackMotion();        // body at 0x8018D7CC (USA)
    virtual int GetDamageMotion() const;  // body at 0x8018D7B8 (USA)
    virtual int GetDeadMotion() const;    // body at 0x8018D7A4 (USA)
    virtual int GetGuardMotion();         // body at 0x8018D79C (USA)
    virtual void UpdateMovement(float dt);
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void LoadSetData(SetAdapter *owner);
    virtual void PlayAppearEffect();
    /* These attacks use either the stick or the vacuum. */
    void StartWeaponAttack();
    void EndWeaponAttack();
    /* On knockback the soldier leaves a live Air Saucer and clears the ride setting so
     * SetupDisplay won't create another one. The vehicle method names follow BkNinja. */
    void LeaveVehicle();
    // The destructor asks the saucer's task to finish unless the enemy is already finishing.
    void DestroyVehicle();
    // Tests the control's target position against the search cylinder (name inferred).
    bool IsTargetInBoundary();
    boost::weak_ptr<EnemyShield> CreateShield();

    /* 0x2E8 */ BkSoldierSetData m_setData;
    // Selects the attack motion of an unarmed soldier. NearAttack and Attack choose it by the
    // parity of the frame.
    /* 0x348 */ Grapple m_grapple;
    /* 0x34C */ boost::weak_ptr<EnemyShield> m_shield;
    /* 0x354 */ EnemyWeapon *m_weapon;
    // A hit from the front selects the motions MOTION_DAMAGE_FRONT and MOTION_DEAD_FRONT. A
    // blocked bullet leaves the previous choice in place.
    /* 0x358 */ bool m_hitFromFront;
    // Attack and AttackVacuum enable arm aiming during the attack. Attack also clears the
    // flag on entry and exit. The member name is inferred.
    /* 0x359 */ unsigned char m_aimArm;
    // Unclassified storage; no accesses are identified here.
    /* 0x35A */ unsigned char field_0x35A[0x2];
    // Counts down while the target is in bounds. The two voices alternate across BK soldiers.
    /* 0x35C */ float m_voiceTimer;
    // WARP starts at one second. The delay counts down while the target is inside
    // the boundary. The effect can play once, while the remaining time is nonnegative.
    /* 0x360 */ float m_appearDelay;
    /* 0x364 */ bool m_appearEffectPlayed;
    /* With a weapon equipped, MOTION_EVENT_ATTACK_WINDOW requests a stick attack if its second
     * argument is zero. Each display update consumes the request. The first update without a new
     * request ends an active stick attack. */
    /* 0x365 */ bool m_stickAttackRequested;
    /* 0x366 */ unsigned char field_0x366[0x2];
    /* 0x368 */ boost::weak_ptr<Vehicle::TVehicleBase> m_vehicle;
    // Right arm pitch (x) and yaw (y) in AimSoldierArm. The member name is inferred.
    /* 0x370 */ Angle3 m_armAngles;

  private:
    // Reconstruction safeguard: only a partial view of the class is recovered, so it is not
    // copyable (declared only, as in C++03).
    BkSoldierBase(const BkSoldierBase &);
    BkSoldierBase &operator=(const BkSoldierBase &);
};
CHECK_SIZEOF(BkSoldierBase, 0x380);

/* Original RTTI name. The composite enemy that Create allocates (0x438 bytes, USA 0x8018C71C). */
class BkSoldier : public EnemyTemplate<BkSoldierBase, BkSoldierAI> {
  public:
    BkSoldier(Task *parent, SetAdapter *owner);
    virtual ~BkSoldier();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);

    static const char *s_name;
};

#endif
