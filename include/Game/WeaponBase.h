#ifndef GAME_WEAPONBASE_H
#define GAME_WEAPONBASE_H

#include "Game/CharInfo.h"
#include "Game/WeaponKind.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The model object a weapon may carry at 0x1C (placeholder name: the original class is unknown). */
class WeaponModel;

/* Forward declarations for Weapon::WeaponBase. */

namespace Weapon {

/* The types of the weapons. Each base class passes its own to WeaponBase's constructor; the laser
 * weapons, whose base WeaponLaserBase is a WeaponGunBase, then store Laser themselves. The North
 * American Xbox release prints "Type::Laser" (0xA1960) and calls the others GUN, CANNON, LOCKON,
 * VACUUM and STICK (0xA1960, 0xA0720, 0xA1F30, 0xA2720, 0xA2160). */
namespace Type {
enum { Gun = 1, Cannon, Lockon, Vacuum, Stick, Laser };
} // namespace Type

/* Weapon::WeaponBase (class name from RTTI): the base class of the weapons a character carries
 * (its RTTI derivatives are the gun, laser, lock-on, cannon, vacuum and stick bases). The layout
 * comes from its constructor and destructor, which are defined elsewhere, together with the base
 * implementations of its virtual functions. Member and method names marked inferred are not
 * original; the virtual functions that only the base implements keep placeholder names. */
class WeaponBase {
  public:
    /* Default-constructs field_0x4 and copies the owner, the kind and the type; field_0x1C and the
     * three floats at 0x2C are cleared and m_position is left unset (behaviour inferred). */
    WeaponBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind, int type);
    virtual ~WeaponBase();
    /* Copies position into m_position and rotation into 0x2C to 0x34 (behaviour inferred). Both
     * position and rotation must be non-null (both are dereferenced unconditionally). The rotation
     * type is inferred: the overrides of Weapon::DarkHammer and Weapon::HeavyShot pass the same
     * argument to fn_800632E8 of their model, which Weapon::Item passes a rotation. */
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    /* Per-frame entry point (name inferred); the base does nothing. */
    virtual void Update(float dt);
    /* The next two pass the model at 0x1C to fn_80063130 and fn_80063154 when it exists. */
    virtual void fn_8005CF64();
    virtual void fn_8005CF38();
    /* Returns fn_80051AC8 of m_kind. */
    virtual float fn_8005CF14();
    /* Returns three constants (0, -1, -2.703125) as a vector. */
    virtual Vector3 fn_8005CEF8();
    /* The factor of a shot's recoil and the part of the player's speed that a shot takes away. The
     * base returns the values of the kind's description (Weapon::GetShootReaction,
     * Weapon::GetShootBrake). */
    virtual float GetShootReaction();
    virtual float GetShootBrake();
    /* Returns false (inline; first kept copy is in Game/WeaponAntiAircraftRifle.cpp at USA (GUPE8P)
     * 0x8005C0DC). bool: Player::Shadow::ShadowWeapon tests the low byte of the result
     * (0x8023AC64). */
    virtual bool fn_8005C0DC() {
        return false;
    }

    /* Copies m_position into position and the rotation at 0x2C to 0x34 into rotation, each unless
     * it is null (behaviour from its body; the pointer spellings and const are inferred). The
     * constructor zero-initialises the rotation (0x2C to 0x34) but leaves m_position uninitialised,
     * so m_position must be set (for example via fn_8005CFF0) before requesting a non-null
     * position. */
    void fn_8005CF90(Vector3 *position, UnkRotation3 *rotation) const;

    /* The character info that carries the weapon (name inferred). The out-of-line copy the linker
     * kept is at 0x80065034. */
    boost::weak_ptr<CharInfo> GetOwner() const {
        return m_owner;
    }

    /* The weapon kind (name inferred). The out-of-line copy the linker kept is at USA (GUPE8P)
     * 0x8023B548, behind ShadowWeapon::Update, which calls it. */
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

    /* A weak pointer to the weapon itself: Weapon::CreateWeapon stores the
     * shared_ptr<Weapon::WeaponBase> it creates here (USA (GUPE8P) 0x8005BC68), and the copy of
     * lock the vacuum weapons call (0x80226660) builds its result with that pointer type's
     * functions (0x8005BEDC, 0x8005BCA4, 0x8005BD24). */
    /* 0x04 */ boost::weak_ptr<WeaponBase> field_0x4;
    /* 0x0C */ boost::weak_ptr<CharInfo> m_owner; /* name inferred */
    /* The index in the weapon table (Game/Weapon.h) and the class of the weapon. The North American
     * Xbox release prints them as "Kind[%d]" and "type[%d]" (0xA1960, 0xA01C0). */
    /* 0x14 */ Kind::Id m_kind;
    /* 0x18 */ int m_type;              /* a Weapon::Type */
    /* 0x1C */ WeaponModel *field_0x1C; /* cleared by the constructor */
    /* 0x20 */ Vector3 m_position;      /* the weapon's sounds play here (name inferred) */
    /* 0x2C */ float field_0x2C;
    /* 0x30 */ float field_0x30;
    /* 0x34 */ float field_0x34;
};
CHECK_SIZEOF(Weapon::WeaponBase, 0x38);

} // namespace Weapon

#endif
