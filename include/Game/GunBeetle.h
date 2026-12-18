#ifndef GAME_GUNBEETLE_H
#define GAME_GUNBEETLE_H

#include "Game/FlyerCommonBase.h"
#include "Game/EnemyTemplate.h"
#include "Game/GunBeetleAI.h"
#include "Game/EnemyWeapon.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* GunBeetleBase's placement parameters (placeholder type name): the shared flyer layout and the
 * four entries after PathMirror in the gadget's parameter table. */
struct UnkGunBeetleSetData_801949C0 : public UnkFlyerSetData_801907A8 {
    UnkGunBeetleSetData_801949C0();

    /* 0x38 */ int bodyType;
    /* 0x3C */ int weaponType;
    /* 0x40 */ float sparkDischarge;
    /* 0x44 */ float sparkWait;
};
CHECK_SIZEOF(UnkGunBeetleSetData_801949C0, 0x48);

/* Per WeaponType: muzzle offset x, y and the fire interval. Name inferred from its use. */
extern const float GunBeetleGunMuzzleParams[5][3];
/* Per WeaponType: EnemyWeapon type, 0 for none. Name inferred from its use. */
extern const int GunBeetleGunWeaponIds[5];

/* The gun that GunBeetleBase carries at 0x358 (placeholder type name; layout from fn_80194C84 and
 * its users). */
struct UnkGunBeetleGun_80194C84 {
    UnkGunBeetleGun_80194C84(const boost::weak_ptr<CharInfo> &owner, int weaponType)
        : m_muzzleOffset(GunBeetleGunMuzzleParams[weaponType]) {
        m_state = 0;
        if (GunBeetleGunWeaponIds[weaponType] != 0) {
            m_weapon = new EnemyWeapon(owner, GunBeetleGunWeaponIds[weaponType]);
        } else {
            m_weapon = NULL;
        }
        m_muzzleFrame = NULL;
        m_enabled = false;
        m_timer = 0.0f;
        field_0x18 = 0.0f;
    }
    ~UnkGunBeetleGun_80194C84() {
        if (m_weapon != NULL) {
            delete m_weapon;
            m_weapon = NULL;
        }
    }

    /* Places the weapon at the muzzle and fires it every interval while enabled; without an
     * EnemyWeapon it spawns a fn_80209B58 shot there instead (name and summary inferred). */
    void fn_80194A08(float dt);

    /* 0x00 */ int m_state;                 // 0 = idle, 1 = warming up, 2 = firing (names inferred)
    /* 0x04 */ EnemyWeapon *m_weapon;       // NULL for weapon types without an EnemyWeapon
    /* 0x08 */ const float *m_muzzleOffset; // x and y of the muzzle offset, then the fire interval
    /* 0x0C */ Fn8040Matrix34 *m_muzzleFrame;
    /* 0x10 */ bool m_enabled;
    /* 0x14 */ float m_timer;
    /* 0x18 */ float field_0x18; // set to sparkDischarge for weapon type 2
};
CHECK_SIZEOF(UnkGunBeetleGun_80194C84, 0x1C);

/* Creates the gun for a WeaponType. */
UnkGunBeetleGun_80194C84 *fn_80194C84(const boost::weak_ptr<CharInfo> &owner, int weaponType);

/* Original RTTI name; EnemyTemplate<GunBeetleBase, GunBeetleAI> combines it with GunBeetleAI, whose
 * constructor casts the enemy's display component to it. Only the destructor and the members that
 * GunBeetleAI uses are declared; its own storage is not classified. Its type record (base list
 * 0x8052F2A0, USA) places the shared EnemyReferer base, the last 4 bytes, at 0x3A4. */
class GunBeetleBase : public FlyerCommonBase {
  public:
    /* The original (0x8019475C, USA) first handles the object held at 0x358, if any: it deletes
     * the object that one holds at 0x4 through its virtual destructor when set and clears that
     * pointer, then deletes it and clears 0x358. When locking the weak pointer to an effect element
     * at 0x35C gives a non-null shared pointer, it clears bit 0 of the element's word at 0x18. It
     * calls fn_801D455C on each UnkSoundHandle_801D3DC8 at 0x36C and 0x388 whose first word is set,
     * then destroys the weak pointer and runs FlyerCommonBase's destructor. */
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
    virtual int fn_8019B4D0();
    virtual int fn_80180C58();
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_801919C0();
    virtual void fn_8019B3A0();
    virtual void fn_8019B3A8(float dt);

    float fn_80194484();

    /* 0x310 */ UnkGunBeetleSetData_801949C0 m_setData;
    /* 0x358 */ UnkGunBeetleGun_80194C84 *m_gun;
    /* 0x35C */ boost::weak_ptr<Effect::System::EffectElement> field_0x35C;
    /* 0x364 */ int m_sparkState; // 0 = not started, 1 = waiting, 2 = discharging (names inferred)
    /* 0x368 */ float m_sparkTimer;
    /* 0x36C */ UnkSoundHandle_801D3DC8 field_0x36C;
    /* 0x388 */ UnkSoundHandle_801D3DC8 m_sparkSound;
};
CHECK_SIZEOF(GunBeetleBase, 0x3A8);

class Task;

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
