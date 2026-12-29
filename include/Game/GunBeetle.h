#ifndef GAME_GUNBEETLE_H
#define GAME_GUNBEETLE_H

#include "Game/FlyerCommonBase.h"
#include "Game/EffectElement.h"
#include "Game/EnemyWeapon.h"
#include "Game/AudioLoopHandle.h"
#include "boost/weak_ptr.hpp"
#include "Game/GunBeetleAI.h"
#include "Game/EnemyTemplate.h"
#include "layout_check.h"

class CharInfo;
class Task;
class SetAdapter;

/* GunBeetleBase's placement parameters (type name inferred): the shared flyer layout followed by
 * the BodyType, WeaponType, SparkDischarge and SparkWait entries of its parameter table. */
struct GunBeetleSetData : public FlyerSetData {
    GunBeetleSetData();

    /* 0x38 */ int bodyType;
    /* 0x3C */ int weaponType;
    /* 0x40 */ float sparkDischarge;
    /* 0x44 */ float sparkWait;
};
CHECK_SIZEOF(GunBeetleSetData, 0x48);

/* A weapon type's mount offset and firing interval (placeholder type name; the table at 0x804C9C70,
 * USA). */
struct UnkGunBeetleWeaponType_804C9C70 {
    /* 0x0 */ float offsetX;
    /* 0x4 */ float offsetY;
    /* 0x8 */ float interval;
};
CHECK_SIZEOF(UnkGunBeetleWeaponType_804C9C70, 0xC);

/* The weapon a GunBeetle carries (placeholder type name, after the address of Create, USA). Every
 * WeaponType except 4 gets this record; its weapon object exists only for the types with a weapon
 * kind (0, 1 and 3). */
struct UnkGunBeetleWeapon_80194C84 {
    /* weaponType is the index of the WeaponType parameter. Defined in GunBeetle.cpp.
     * Matching workaround: an inferred inline constructor, of which no copy is known. Create stays
     * a call at its two callers (USA (GUPE8P) 0x801940BC and 0x801944DC), which the compiler does
     * only to a function that contains a call that could be expanded as well. The PS2 release
     * (SLUS-21261) has the constructor expanded in Create too (0x423FA0). Revisit when a release
     * with a copy turns up. */
    UnkGunBeetleWeapon_80194C84(const boost::weak_ptr<CharInfo> &owner, int weaponType);
    /* Allocates and constructs the record (name inferred). */
    static UnkGunBeetleWeapon_80194C84 *Create(const boost::weak_ptr<CharInfo> &owner,
                                               int weaponType);
    /* Places the weapon at its offset in the followed frame and runs the firing cycle: idle (0)
     * until firing is enabled, a 0.5 s delay (1), then one shot per interval (2). Types without a
     * weapon object fire a spark instead (names inferred). */
    void Update(float dt);
    /* Matching workaround: inferred inline member. The update calls GetAlpha before
     * testing the inner weapon pointer (USA (GUPE8P) 0x801941E4, PS2 (SLUS-21261)
     * 0x4234B0). Passing the result to this member preserves that call. Writing the
     * null check in the update loses it. Revisit if a build retains the member. */
    void SetAlpha(float alpha) {
        if (m_weapon != 0) {
            m_weapon->SetAlpha(alpha);
        }
    }
    ~UnkGunBeetleWeapon_80194C84() {
        if (m_weapon != 0) {
            delete m_weapon;
            m_weapon = 0;
        }
    }

    /* 0x00 */ int m_state;
    /* 0x04 */ EnemyWeapon *m_weapon;
    /* 0x08 */ const UnkGunBeetleWeaponType_804C9C70 *m_type;
    /* 0x0C */ const Matrix34 *m_frame; // the matrix the weapon follows; none until set
    /* 0x10 */ bool m_firing;
    /* 0x14 */ float m_timer;
    /* 0x18 */ float m_sparkTime; // passed to the spark; the SparkDischarge time
};
CHECK_SIZEOF(UnkGunBeetleWeapon_80194C84, 0x1C);

/* Original RTTI name; EnemyTemplate<GunBeetleBase, GunBeetleAI> combines it with GunBeetleAI, whose
 * constructor casts the enemy's display component to it. Virtual functions are declared in the
 * order the original appends them to the inherited tables. Its type record (base list 0x8052F2A0,
 * USA) places the shared EnemyReferer base, the last 4 bytes, at 0x3A4. */
class GunBeetleBase : public FlyerCommonBase {
  public:
    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants like those of the other enemies. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_CAUTION = 1;
    static const int MOTION_DAMAGE = 2;

    /* The values of FlyerSetData::actionType, named after the labels of the E3 2005 prototype
     * (G9SJ8P), "ActionType : NONE", "SPARK" and "ATTACK" (0x80428E80 to 0x80428EA8). SPARK is the
     * spark around the enemy that m_sparkState describes, ATTACK the use of its weapon. */
    enum ActionType { ACTION_NONE = 0, ACTION_SPARK = 1, ACTION_ATTACK = 2 };

    /* The values of m_sparkState. */
    enum SparkState { SPARK_STATE_START = 0, SPARK_STATE_WAIT = 1, SPARK_STATE_DISCHARGE = 2 };

    GunBeetleBase();
    virtual ~GunBeetleBase();
    virtual void CheckAppearance();
    // Defined in the class: the DOL keeps the GunBeetleAI file's copy (0x80184620, USA), which
    // follows its first caller there.
    virtual bool FollowsPath() {
        return m_setData.appearType == APPEAR_PATH;
    }
    virtual bool CanAttack();
    virtual void StartAttack();
    virtual void StopAttack();
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual ScoreId GetScoreId();
    virtual void OnDeath();
    virtual float GetMaxHp() const;
    virtual int GetWaitMotion() const;
    virtual int GetMoveMotion();
    virtual int GetFallMotion();
    virtual int GetCautionMotion() const;
    virtual int GetAttackMotion();
    virtual int GetDamageMotion() const;
    virtual int GetDeadMotion() const;
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void LoadSetData(SetAdapter *owner);
    virtual void CreateRender();
    virtual void SetupDisplay();
    virtual void UpdateDisplay(float dt);

    /* 0x310 */ GunBeetleSetData m_setData;
    /* 0x358 */ UnkGunBeetleWeapon_80194C84 *m_weapon;
    /* 0x35C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x364 */ int m_sparkState;             /* a SparkState; it changes only with ACTION_SPARK */
    /* 0x368 */ float m_sparkTimer;           // counts down the SparkWait or SparkDischarge time
    /* 0x36C */ AudioLoopHandle m_flySound;   // SE_EN054_KUMIFLYING, started by the update
    /* 0x388 */ AudioLoopHandle m_sparkSound; // SE_EN058_KUMISPARK, while discharging
};
CHECK_SIZEOF(GunBeetleBase, 0x3A8);

/* Original RTTI name: the GUN_BEETLE gadget. */
class GunBeetle : public EnemyTemplate<GunBeetleBase, GunBeetleAI> {
  public:
    GunBeetle(Task *parent, SetAdapter *owner);
    virtual ~GunBeetle();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF(GunBeetle, 0x470);

#endif
