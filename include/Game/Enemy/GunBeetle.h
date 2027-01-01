#ifndef GAME_ENEMY_GUNBEETLE_H
#define GAME_ENEMY_GUNBEETLE_H

#include "Game/Enemy/FlyerCommonBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Enemy/EnemyWeapon.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "boost/weak_ptr.hpp"
#include "Game/Enemy/AI/GunBeetleAI.h"
#include "Game/Enemy/EnemyTemplate.h"
#include "layout_check.h"

class CharInfo;
class Task;
class SetAdapter;

/* GunBeetleBase's placement parameters (type name inferred): the shared flyer layout followed by
 * the BodyType, WeaponType, SparkDischarge and SparkWait entries of its parameter table. */
struct GunBeetleSetData : public FlyerSetData {
    GunBeetleSetData();

    /* 0x38 */ int bodyType;   /* a GunBeetleBase::BodyType */
    /* 0x3C */ int weaponType; /* a GunBeetleWeapon::Type */
    /* How long the spark of ACTION_SPARK lasts, in seconds, and the fuse time of the bombs of
     * GunBeetleWeapon::TYPE_BOMB. */
    /* 0x40 */ float sparkDischarge;
    /* 0x44 */ float sparkWait; /* the time between two sparks */
};
CHECK_SIZEOF(GunBeetleSetData, 0x48);

/* What each GunBeetleWeapon::Type has besides its weapon kind (type name inferred; the table is at
 * 0x804C9C70, USA). */
struct GunBeetleWeaponParam {
    /* The place of the weapon in the frame that it follows. */
    /* 0x0 */ float offsetX;
    /* 0x4 */ float offsetY;
    /* 0x8 */ float interval; /* the seconds between two shots */
};
CHECK_SIZEOF(GunBeetleWeaponParam, 0xC);

/* What a GunBeetle shoots with (name inferred, as those of its members). The enemy has one for
 * every WeaponType except TYPE_NONE. */
class GunBeetleWeapon {
  public:
    /* The values of GunBeetleSetData::weaponType. The first three are named after the labels of the
     * E3 2005 prototype (G9SJ8P), "Weapon : AUTO_RIFLE", "MISSILE" and "BAKUDAN" (bomb; 0x80428EEC
     * to 0x80428F14), and TYPE_SUB_MACHINE_GUN after its weapon kind. */
    enum Type {
        TYPE_AUTO_RIFLE = 0,
        TYPE_MISSILE = 1,
        TYPE_BOMB = 2,
        TYPE_SUB_MACHINE_GUN = 3,
        TYPE_NONE = 4
    };

    /* The firing cycle. It is an enumeration because the PS2 release (SLUS-21261) stores it as one
     * byte (0x424004). */
    enum State {
        STATE_IDLE = 0,  /* until m_firing is set */
        STATE_DELAY = 1, /* half a second */
        STATE_FIRE = 2   /* a shot after each interval */
    };

    /* Defined in GunBeetle.cpp.
     * Matching workaround: an inferred inline constructor, of which no copy is known. Create stays
     * a call at its two callers (USA (GUPE8P) 0x801940BC and 0x801944DC), which the compiler does
     * only to a function that contains a call that could be expanded as well. The PS2 release
     * (SLUS-21261) has the constructor expanded in Create too (0x423FA0). Revisit when a release
     * with a copy turns up. */
    GunBeetleWeapon(const boost::weak_ptr<CharInfo> &owner, Type type);
    static GunBeetleWeapon *Create(const boost::weak_ptr<CharInfo> &owner, Type type);
    /* Places the weapon at its offset in the followed frame and goes on with the firing cycle.
     * TYPE_BOMB has no EnemyWeapon: it leaves a ThrowBomb at that place, which explodes when its
     * fuse time is over. */
    void Update(float dt);
    /* Matching workaround: inferred inline member. The update calls GetAlpha before
     * testing the inner weapon pointer (USA (GUPE8P) 0x801941E4, PS2 (SLUS-21261)
     * 0x4234B0). Passing the result to this member preserves that call. Writing the
     * null check in the update loses it. Revisit if a build retains the member. */
    void SetAlpha(float alpha) {
        if (m_weapon) {
            m_weapon->SetAlpha(alpha);
        }
    }
    ~GunBeetleWeapon() {
        if (m_weapon) {
            delete m_weapon;
            m_weapon = 0;
        }
    }

    /* 0x00 */ State m_state;
    /* 0x04 */ EnemyWeapon *m_weapon; /* null for TYPE_BOMB */
    /* 0x08 */ const GunBeetleWeaponParam *m_param;
    /* 0x0C */ const Matrix34 *m_frame; /* the matrix that the weapon follows; null until set */
    /* 0x10 */ bool m_firing;
    /* 0x14 */ float m_timer;
    /* 0x18 */ float m_fuseTime; /* of the bombs of TYPE_BOMB: the parameter SparkDischarge */
};
CHECK_SIZEOF(GunBeetleWeapon, 0x1C);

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

    /* The values of GunBeetleSetData::bodyType, named after the models BEETLEBOMB_DFF and
     * BEETLEGOLD_DFF. The golden one has twice the health, see GetMaxHp. */
    enum BodyType { BODY_NORMAL = 0, BODY_GOLD = 1 };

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

    /* Matching workaround: this inline getter is inferred. The PS2 release (SLUS-21261) loads one
     * byte of the 32-bit field in OnDeath, SetupDisplay and ResetFromSetData (0x423798, 0x4235A0
     * and 0x423114), but the whole word for the last test of ResetFromSetData (0x4231D4). On the
     * GameCube a read of the field gives the same code. Revisit if a build retains the getter. */
    GunBeetleWeapon::Type GetWeaponType() const {
        return static_cast<GunBeetleWeapon::Type>(m_setData.weaponType);
    }

    /* 0x310 */ GunBeetleSetData m_setData;
    /* 0x358 */ GunBeetleWeapon *m_weapon;
    /* 0x35C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x364 */ int m_sparkState;             /* a SparkState; it changes only with ACTION_SPARK */
    /* 0x368 */ float m_sparkTimer;           // counts down the SparkWait or SparkDischarge time
    /* 0x36C */ AudioLoopHandle m_flySound;   // SE_EN054_KUMIFLYING, started by the update
    /* 0x388 */ AudioLoopHandle m_sparkSound; // SE_EN058_KUMISPARK, while discharging
};
CHECK_SIZEOF_GC(GunBeetleBase, 0x3A8);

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
CHECK_SIZEOF_GC(GunBeetle, 0x470);
CHECK_SIZEOF_PS2(GunBeetle, 0x570);

#endif
