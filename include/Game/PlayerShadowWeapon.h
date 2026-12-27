#ifndef GAME_PLAYERSHADOWWEAPON_H
#define GAME_PLAYERSHADOWWEAPON_H

#include "Game/PlayerWeaponBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Weapon {
class WeaponBase;
}

namespace Player {
namespace Shadow {

/* Player::Shadow::ControlWeaponBase (class name from RTTI): the control object ShadowWeapon makes
 * for the type of the held weapon (vtable USA (GUPE8P) 0x80547B90; its deleting destructor is
 * emitted in PlayerShadowWeapon.cpp). Update's name is inferred from ShadowWeapon::Update, which
 * calls it with its time step. The derived constructors (Lockon at 0x8023D488, Stick at 0x8023D708)
 * store the owner between the base and the derived vtable pointer, so the owner is a base
 * member. */
class ShadowWeapon;
class ControlWeaponBase {
  public:
    explicit ControlWeaponBase(ShadowWeapon *owner) : m_owner(owner) {}
    virtual ~ControlWeaponBase() {}
    virtual void Update(float dt) = 0;

  protected:
    /* 0x4 */ ShadowWeapon *m_owner;
};
} // namespace Shadow
struct IKEventArgs;
namespace Shadow {

/* Player::Shadow::ShadowWeapon (class name from RTTI): the weapon a Shadow player holds. It keeps
 * the held Weapon::WeaponBase at 0x34 and the control object made for its type at 0x3C. Method
 * names are inferred unless noted; the vtable is at USA (GUPE8P) 0x80547B3C. */
class ShadowWeapon : public WeaponBase {
  public:
    /* Bit indices of m_flags (names inferred from ShadowWeapon and the five ControlWeaponBase
     * implementations). */
    enum Flag {
        FLAG_TRIGGER = 0,   /* trigger held */
        FLAG_CANCEL = 1,    /* attack cancel requested */
        FLAG_ATTACKING = 2, /* attack/burst/charge/vacuum active */
        FLAG_FIRED = 3,     /* shot fired on the current update */
        FLAG_MELEE_HIT = 4  /* melee hit landed on the current update */
    };

    ShadowWeapon(Task *parent, const boost::shared_ptr<PlayerBase> &owner);
    virtual ~ShadowWeapon();
    virtual void Update(float dt);
    virtual void UnkSlot2(Weapon::Kind::Id kind, int ammo);
    virtual void fn_800ADDD8(const boost::shared_ptr<Weapon::WeaponBase> &arg0, int arg1);
    virtual boost::shared_ptr<Weapon::WeaponBase> fn_800813B8();
    virtual Weapon::Kind::Id UnkSlot5();
    virtual int UnkSlot6();
    virtual float UnkSlot7();
    virtual void UnkSlot8();
    virtual void UnkSlot9();
    virtual void UnkSlot10();
    virtual void UnkSlot11();
    virtual void UnkSlot12();
    virtual void UnkSlot13();
    virtual void UnkSlot14();
    virtual bool UnkSlot15();
    virtual bool UnkSlot16();
    virtual bool UnkSlot17();
    virtual bool UnkSlot18();

    /* Allocates and constructs a ShadowWeapon under parent for player (name inferred). */
    static ShadowWeapon *Create(Task *parent, const boost::shared_ptr<PlayerBase> &player);

    /* Non-virtual helpers (names inferred). */
    void OnIKEvent(IKEventArgs &args);
    void ReleaseWeapon();
    void CreateWeapon(Weapon::Kind::Id kind, int ammo);
    void SetWeapon(const boost::shared_ptr<Weapon::WeaponBase> &weapon, int ammo);
    void UpdateWeaponTransform();
    bool HasAmmo();
    void AddAmmo(int amount);
    void SetAmmo(int ammo);
    int GetAmmo();
    void DisableWeaponIK();
    void EnableWeaponIK();
    void DropWeapon();

    /* 0x30 */ UnkBitFlagWord<unsigned long> m_flags;
    /* 0x34 */ boost::shared_ptr<Weapon::WeaponBase> m_weapon;
    /* 0x3C */ ControlWeaponBase *m_control;
    /* 0x40 */ Vector3 m_recoil;
    /* 0x4C */ Vector3 m_gripOffset;
    /* 0x58 */ float m_gripAngle; /* degrees: 90 times fn_8005B92C of the weapon kind */
    /* 0x5C */ u32 field_0x5C;    /* not touched by the constructor; size from Create */
};
CHECK_SIZEOF(ShadowWeapon, 0x60);

/* Make the control object for each held weapon type (Gun and Laser, Cannon, Lockon, Stick and
 * Vacuum); each is defined with its class in its own translation unit (names inferred). */
ControlWeaponBase *CreateControlGun(ShadowWeapon *owner,
                                    const boost::shared_ptr<Weapon::WeaponBase> &weapon);
ControlWeaponBase *CreateControlCannon(ShadowWeapon *owner,
                                       const boost::shared_ptr<Weapon::WeaponBase> &weapon);
ControlWeaponBase *CreateControlLockon(ShadowWeapon *owner,
                                       const boost::shared_ptr<Weapon::WeaponBase> &weapon);
ControlWeaponBase *CreateControlStick(ShadowWeapon *owner,
                                      const boost::shared_ptr<Weapon::WeaponBase> &weapon);
ControlWeaponBase *CreateControlVacuum(ShadowWeapon *owner,
                                       const boost::shared_ptr<Weapon::WeaponBase> &weapon);

} // namespace Shadow
} // namespace Player

#endif
