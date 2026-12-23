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
 * for the kind of the held weapon (vtable USA (GUPE8P) 0x80547B90; its deleting destructor is
 * emitted in PlayerShadowWeapon.cpp). Update's name is inferred from ShadowWeapon::Update, which
 * calls it with its time step. The derived constructors (Lockon at 0x8023D488, Stick at 0x8023D708)
 * store the owner between the base and the derived vtable pointer, so the owner is a base member. */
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
 * the held Weapon::WeaponBase at 0x34 and the control object made for its kind at 0x3C. Method
 * names are inferred unless noted; the vtable is at USA (GUPE8P) 0x80547B3C. */
class ShadowWeapon : public WeaponBase {
  public:
    ShadowWeapon(Task *parent, const boost::shared_ptr<PlayerBase> &owner);
    virtual ~ShadowWeapon();
    virtual void Update(float dt);
    virtual void UnkSlot2(int arg0, int arg1);
    virtual void fn_800ADDD8(const boost::shared_ptr<Weapon::WeaponBase> &arg0, int arg1);
    virtual boost::shared_ptr<Weapon::WeaponBase> fn_800813B8();
    virtual Weapon::WeaponType UnkSlot5();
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

    /* Non-virtual helpers (names inferred). */
    void fn_8023A000(IKEventArgs &args);
    void ReleaseWeapon();
    void fn_8023A248(int type, int ammo);
    void SetWeapon(const boost::shared_ptr<Weapon::WeaponBase> &weapon, int ammo);
    void fn_8023AA28();
    bool fn_8023AAB4();
    void AddAmmo(int amount);
    void SetAmmo(int ammo);
    int GetAmmo();
    void fn_8023AC40();
    void fn_8023ACA4();
    void DropWeapon();

    /* 0x30 */ UnkBitFlagWord<unsigned long> m_flags;
    /* 0x34 */ boost::shared_ptr<Weapon::WeaponBase> m_weapon;
    /* 0x3C */ ControlWeaponBase *m_control;
    /* 0x40 */ Vector3 m_recoil;
    /* 0x4C */ Vector3 m_gripOffset;
    /* 0x58 */ float m_gripAngle; /* degrees: 90 times fn_8005B92C of the weapon type */
    /* 0x5C */ u32 field_0x5C;    /* not touched by the constructor; size from fn_80239FB0 */
};
CHECK_SIZEOF(ShadowWeapon, 0x60);

} // namespace Shadow
} // namespace Player

/* Make the control object for the kinds of held weapon; each is defined with its class in one of
 * the files that follow (placeholder names, C linkage until those files are decompiled; the kind
 * is the weapon's field_0x18: 1 and 6, 2, 3, 5 and 4). */
extern "C" {
Player::Shadow::ControlWeaponBase *fn_8023BEDC(Player::Shadow::ShadowWeapon *owner,
                                               const boost::shared_ptr<Weapon::WeaponBase> &weapon);
Player::Shadow::ControlWeaponBase *fn_8023B734(Player::Shadow::ShadowWeapon *owner,
                                               const boost::shared_ptr<Weapon::WeaponBase> &weapon);
Player::Shadow::ControlWeaponBase *fn_8023D150(Player::Shadow::ShadowWeapon *owner,
                                               const boost::shared_ptr<Weapon::WeaponBase> &weapon);
Player::Shadow::ControlWeaponBase *fn_8023D560(Player::Shadow::ShadowWeapon *owner,
                                               const boost::shared_ptr<Weapon::WeaponBase> &weapon);
Player::Shadow::ControlWeaponBase *fn_8023D7D0(Player::Shadow::ShadowWeapon *owner,
                                               const boost::shared_ptr<Weapon::WeaponBase> &weapon);
}

#endif
