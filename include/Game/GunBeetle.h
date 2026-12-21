#ifndef GAME_GUNBEETLE_H
#define GAME_GUNBEETLE_H

#include "Game/FlyerCommonBase.h"
#include "Game/EffectElement.h"
#include "Game/EnemyWeapon.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "boost/weak_ptr.hpp"
#include "Game/GunBeetleAI.h"
#include "Game/EnemyTemplate.h"
#include "layout_check.h"

class CharInfo;
class Task;
class UnkGadgetOwner_800C9CD0;

/* GunBeetleBase's placement parameters (placeholder type name): the shared flyer layout followed by
 * the BodyType, WeaponType, SparkDischarge and SparkWait entries of its parameter table. */
struct UnkGunBeetleSetData_801949C0 : public UnkFlyerSetData_801907A8 {
    UnkGunBeetleSetData_801949C0();

    /* 0x38 */ int bodyType;
    /* 0x3C */ int weaponType;
    /* 0x40 */ float sparkDischarge;
    /* 0x44 */ float sparkWait;
};
CHECK_SIZEOF(UnkGunBeetleSetData_801949C0, 0x48);

/* A weapon type's mount offset and firing interval (placeholder type name; the table at 0x804C9C70,
 * USA). */
struct UnkGunBeetleWeaponType_804C9C70 {
    /* 0x0 */ float offsetX;
    /* 0x4 */ float offsetY;
    /* 0x8 */ float interval;
};
CHECK_SIZEOF(UnkGunBeetleWeaponType_804C9C70, 0xC);

/* The weapon a GunBeetle carries (placeholder type name; layout from its constructor at
 * 0x80194C84, USA). Every WeaponType except 4 gets this record; its weapon object exists only
 * for the types whose kind is nonzero (0, 1 and 3). */
struct UnkGunBeetleWeapon_80194C84 {
    /* Allocates the record for weaponType (index of the WeaponType parameter; name inferred). */
    static UnkGunBeetleWeapon_80194C84 *Create(const boost::weak_ptr<CharInfo> &owner,
                                               int weaponType);
    /* Places the weapon at its offset in the followed frame and runs the firing cycle: idle (0)
     * until firing is enabled, a 0.5 s delay (1), then one shot per interval (2). Types without a
     * weapon object fire a spark instead (names inferred). */
    void Update(float dt);
    /* Passes alpha to m_weapon's fn_801AA8E4 when m_weapon is non-null (name inferred).
     * Matching workaround: this inline member has no out-of-line copy of its own; it stands for
     * the original wrapper that evaluates its argument before the m_weapon null check and keeps
     * inline GunBeetleBase::fn_80194484() out of line at level=1 so its weak copy is emitted
     * ahead of the weak EnemyDispFunc::fn_8019448C copy after GunBeetleBase::fn_8019B3A8.
     * Without it, inline fn_80194484() expands into fn_8019B3A8 (191 vs 192 words, 3 differing
     * words, out-of-line copy absent), while a non-inline fn_80194484() emits after fn_8019448C
     * with strong binding (67 of 69 functions in order). Revisit when the original weapon
     * wrapper method is identified. */
    void SetAlpha(float alpha) {
        if (m_weapon != 0) {
            m_weapon->fn_801AA8E4(alpha);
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
    /* 0x0C */ const Fn8040Matrix34 *m_frame; // the matrix the weapon follows; none until set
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
    GunBeetleBase();
    virtual ~GunBeetleBase();
    virtual void fn_801A7FA0();
    // Defined in the class: the DOL keeps the GunBeetleAI file's copy (0x80184620, USA), which
    // follows its first caller there.
    virtual bool fn_80183ACC() {
        return m_setData.appearType == 1;
    }
    virtual bool fn_80183AC4();
    virtual void fn_80183AD4();
    virtual void fn_80183A58();
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual int fn_80191A58();
    virtual void fn_801A84DC();
    virtual float fn_8019B4E8() const;
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8019B4C8();
    virtual int fn_8018019C() const;
    virtual int fn_8017FA78();
    virtual int fn_8019B4D0() const;
    virtual int fn_80180C58() const;
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_801919C0();
    virtual void fn_8019B3A0();
    virtual void fn_8019B3A8(float dt);

    /* Returns field_0xEC, the alpha value the update passes to the weapon (name a placeholder).
     * Defined in the class so the call through UnkGunBeetleWeapon_80194C84::SetAlpha emits its
     * out-of-line copy (USA 0x80194484) after fn_8019B3A8 and ahead of EnemyDispFunc::fn_8019448C. */
    float fn_80194484() const {
        return field_0xEC;
    }

    /* 0x310 */ UnkGunBeetleSetData_801949C0 m_setData;
    /* 0x358 */ UnkGunBeetleWeapon_80194C84 *m_weapon;
    /* 0x35C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    // ActionType 1 cycle: 0 start, 1 waiting, 2 discharging (names inferred).
    /* 0x364 */ int m_sparkState;
    /* 0x368 */ float m_sparkTimer; // counts down the SparkWait or SparkDischarge time
    /* 0x36C */ UnkSoundHandle_801D3DC8 m_flySound;   // sound 0x6036, started by the update
    /* 0x388 */ UnkSoundHandle_801D3DC8 m_sparkSound; // sound 0x603A, while discharging
};
CHECK_SIZEOF(GunBeetleBase, 0x3A8);

/* Original RTTI name: the GUN_BEETLE gadget. */
class GunBeetle : public EnemyTemplate<GunBeetleBase, GunBeetleAI> {
  public:
    GunBeetle(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~GunBeetle();
    /* Allocates the enemy under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);
    static const char *s_name;
};
CHECK_SIZEOF(GunBeetle, 0x470);

#endif
