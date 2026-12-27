#ifndef GAME_WEAPONBASE_H
#define GAME_WEAPONBASE_H

#include "Game/CharInfo.h"
#include "Game/WeaponKind.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class WeaponModel;

namespace Weapon {

/* The types of the weapons. Each base class passes its own to WeaponBase's constructor; the laser
 * weapons, whose base WeaponLaserBase is a WeaponGunBase, then store Laser themselves. The North
 * American Xbox release prints "Type::Laser" (0xA1960) and calls the others GUN, CANNON, LOCKON,
 * VACUUM and STICK (0xA1960, 0xA0720, 0xA1F30, 0xA2720, 0xA2160). */
namespace Type {
enum { Gun = 1, Cannon, Lockon, Vacuum, Stick, Laser };
} // namespace Type

/* Weapon::WeaponBase (class name from RTTI): the base class of the weapons a character carries. Its
 * RTTI derivatives are the gun, laser, lock-on, cannon, vacuum and stick bases. The names of its
 * functions and members are inferred. */
class WeaponBase {
  public:
    /* Clears the model and the rotation. m_position stays unset until the first SetTransform. */
    WeaponBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind, int type);
    virtual ~WeaponBase();
    /* Stores the position and the rotation, which must not be null. A weapon with a model moves it
     * there too. */
    virtual void SetTransform(const Vector3 *position, const UnkRotation3 *rotation);
    /* Called every frame; the base does nothing. */
    virtual void Update(float dt);
    /* Show and hide the model, when there is one. */
    virtual void Show();
    virtual void Hide();
    /* Returns the range of the weapon's bullet (Weapon::Bullet::GetRange). */
    virtual float GetRange();
    /* Where the hand with the weapon is, from the shoulder on, in the player's axes
     * (ShadowWeapon::OnIKEvent turns it by the grip angle). */
    virtual Vector3 GetGripOffset();
    /* The factor of a shot's recoil and the part of the player's speed that a shot takes away. The
     * base returns the values of the kind's description (Weapon::GetShootReaction,
     * Weapon::GetShootBrake). */
    virtual float GetShootReaction();
    virtual float GetShootBrake();
    /* Whether the player keeps aiming as long as the weapon is carried (ShadowWeapon::SetWeapon).
     * With every other weapon, ShadowWeapon::EnableWeaponIK and DisableWeaponIK switch the aiming
     * on and off. The original returns a bool: ShadowWeapon tests the low byte (USA (GUPE8P)
     * 0x8023AC64). The first kept copy of this function is in Game/WeaponAntiAircraftRifle.cpp
     * (0x8005C0DC). */
    virtual bool IsAlwaysAimed() {
        return false;
    }

    /* Copies the position and the rotation out; either pointer may be null. The position is unset
     * before the first SetTransform. */
    void GetTransform(Vector3 *position, UnkRotation3 *rotation) const;

    /* The character that carries the weapon. The out-of-line copy the linker kept is at
     * 0x80065034. */
    boost::weak_ptr<CharInfo> GetOwner() const {
        return m_owner;
    }

    /* The weapon kind. The out-of-line copy the linker kept is at 0x8023B548, behind
     * ShadowWeapon::Update, which calls it. */
    Kind::Id GetKind() const {
        return m_kind;
    }

    /* Returns m_type (name inferred).
     * Matching workaround: as CharInfo::GetId, this inline member stands for an unknown original
     * accessor. EnemyWeapon's fn_801AB3F0 and fn_801AB4F4 switch on the word through a smart
     * pointer: the original calls the smart pointer's operator-> out of line and reads the word in
     * place (the bl at 0x801AB414 and 0x801AB520 in the USA release to the operator-> copy at
     * 0x801AB484, which the file keeps). Switching on the member itself expands operator-> in
     * place. The type tests in fn_801AAC40 and fn_801AAC68 read the member directly; the accessor
     * gives the same code there. No out-of-line copy of the accessor is known. Revisit when the
     * original accessor is identified. */
    int GetType() const {
        return m_type;
    }

    /* The weapon itself: Weapon::CreateWeapon stores the pointer that it returns here. */
    /* 0x04 */ boost::weak_ptr<WeaponBase> m_self;
    /* 0x0C */ boost::weak_ptr<CharInfo> m_owner;
    /* The index in the weapon table (Game/Weapon.h) and the class of the weapon. The North American
     * Xbox release prints them as "Kind[%d]" and "type[%d]" (0xA1960, 0xA01C0). */
    /* 0x14 */ Kind::Id m_kind;
    /* 0x18 */ int m_type;           /* a Weapon::Type */
    /* 0x1C */ WeaponModel *m_model; /* the weapon that creates it also deletes it */
    /* 0x20 */ Vector3 m_position;   /* the sticks' sounds play here */
    /* 0x2C */ UnkRotation3 m_rotation;
};
CHECK_SIZEOF(Weapon::WeaponBase, 0x38);

} // namespace Weapon

#endif
