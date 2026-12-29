#ifndef GAME_BKGIANT_H
#define GAME_BKGIANT_H

#include "Game/BkGiantAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/EnemyWalkerCommon.h"
#include "Game/EnemySetData.h"
#include "layout_check.h"

class EnemyWeapon;
class Task;
class SetAdapter;

namespace BkGiant {

/* BkGiant's placement parameters (name inferred), in the order of the BK_GIANT parameter table. */
struct BkGiantSetData : public EnemySetDataCommon {
    /* Repeats EnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in BkGiant's (see EnemySetData). */
    BkGiantSetData() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        appearType = 0;
        weaponType = 0;
        offsetY = 0.0f;
        guard = 1;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* BkGiant::AppearType (0 WAIT, 1 DROP, from the table's labels). */
    /* 0x1C */ int appearType;
    /* BkGiant::WeaponType (0 BLACK_SWORD, 1 DARK_HAMMER, 2 BIG_BARREL). Indexes the weapon kind
     * table unchecked. */
    /* 0x20 */ int weaponType;
    /* Added to the start height for APPEAR_DROP (1). */
    /* 0x24 */ float offsetY;
    /* The "Gurad : ON" entry (spelled so in the table): when set, fn_801A8020 blocks some attacks
     * from the front. */
    /* 0x28 */ int guard;
};
CHECK_SIZEOF(BkGiantSetData, 0x2C);

/* Original RTTI name. Its vtable (0x805502F0, USA (GUPE8P)) appends to the primary part, at
 * 0x234-0x28C, the entries of its overrides of secondary-base slots, in the order declared below;
 * each is also reached through an adjustment thunk in that base's part. */
class BkGiant : public EnemyWalkerCommon {
  public:
    /* Appear modes of BkGiantSetData::appearType (names inferred). */
    enum AppearType { APPEAR_WAIT = 0, APPEAR_DROP = 1 };

    /* Weapon types of BkGiantSetData::weaponType (names inferred). */
    enum WeaponType { WEAPON_BLACK_SWORD = 0, WEAPON_DARK_HAMMER = 1, WEAPON_BIG_BARREL = 2 };

    /* Motion group indices returned by the motion getters and passed to EnemyStatFunc::fn_8017B61C
     * (names inferred; int constants rather than an enum so the ternary returns stay
     * branchless). */
    static const int MOTION_WAIT = 0;
    static const int MOTION_MOVE = 1;
    static const int MOTION_FALL = 2;
    static const int MOTION_GUARD = 3;
    static const int MOTION_SWORD_ATTACK = 4;
    static const int MOTION_HAMMER_ATTACK = 5;
    static const int MOTION_BARREL_ATTACK = 6;
    static const int MOTION_REJECT_ATTACK = 7;
    static const int MOTION_DAMAGE = 8;
    static const int MOTION_DEAD = 9;

    BkGiant();
    virtual ~BkGiant();
    virtual void UpdateDisplay(float dt);                                                   // 0x234
    virtual void fn_801A7FA0();                                                             // 0x238
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param); // 0x23C
    virtual ScoreId GetScoreId();                                                           // 0x240
    virtual bool fn_801A84AC();                                                             // 0x244
    virtual void CreateRender();                                                            // 0x248
    virtual void SetupDisplay();                                                            // 0x24C
    virtual void OnMotionEvent(EnemyMotionEventArg &event);                                 // 0x250
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);                                  // 0x254
    virtual void PlayDeathEffect();                                                         // 0x258
    virtual void PlayAppearEffect();                                                        // 0x25C
    virtual float GetMaxHp() const;                                                         // 0x260
    virtual int fn_8017E14C() const;                                                        // 0x264
    virtual int fn_8017EE98();                                                              // 0x268
    virtual int fn_8019B4C8();                                                              // 0x26C
    virtual int fn_8018019C() const;                                                        // 0x270
    virtual int fn_8017FA78();                                                              // 0x274
    virtual int fn_8019B4D0() const;                                                        // 0x278
    virtual int fn_80180C58() const;                                                        // 0x27C
    virtual int fn_8019B4D8();                                                              // 0x280
    virtual void fn_8019B35C(SetAdapter *owner);                                            // 0x284
    virtual void fn_8019B360(SetAdapter *owner);                                            // 0x288
    virtual void fn_801A84DC();                                                             // 0x28C

    /* Matching workaround: this inline getter and its name are inferred. SetupDisplay loads
     * the weapon type at USA (GUPE8P) 0x80289138 before it builds the first EnemyWeapon
     * argument at 0x80289144. Reading the field directly moves the load after those calls.
     * Revisit if a build retains the getter. */
    int GetWeaponType() const {
        return m_setData.weaponType;
    }

    /* 0x270 */ BkGiantSetData m_setData;
    /* SetupDisplay selects the weapon kind from m_setData.weaponType. fn_801A84DC drops
     * the weapon with a velocity based on the enemy's yaw, then deletes the holder. */
    /* 0x29C */ EnemyWeapon *m_weapon;
    /* fn_801A8020 counts homing attacks that hit. UpdateDisplay clears the count once
     * m_hitTimer exceeds 10 (name inferred). */
    /* 0x2A0 */ int m_hitCount;
    /* UpdateDisplay tracks the time since the last hit recorded by fn_801A8020 (name
     * inferred). */
    /* 0x2A4 */ float m_hitTimer;
    /* UpdateDisplay counts down to the next idle sound and resets the timer to a random
     * value between 8 and 12 (name inferred). */
    /* 0x2A8 */ float m_voiceTimer;
};
CHECK_SIZEOF(BkGiant, 0x2B0);

/* BkGiant::BkGiantTask (class name from RTTI): the BK_GIANT gadget. */
class BkGiantTask : public EnemyTemplate<BkGiant, BkGiantAI> {
  public:
    BkGiantTask(Task *parent, SetAdapter *owner);
    virtual ~BkGiantTask();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF(BkGiantTask, 0x360);

} // namespace BkGiant

#endif
