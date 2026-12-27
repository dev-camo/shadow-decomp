#ifndef GAME_WEAPONITEM_H
#define GAME_WEAPONITEM_H

#include "Game/WeaponKind.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class WeaponModel;
struct UnkWeaponModelDesc_8006465C;

namespace Weapon {

class WeaponBase;

/* Weapon::Item (class name from RTTI, with no bases): a weapon as an object of the stage, which
 * Weapon::CreateItem creates. The constructors create the model, which the destructor deletes, set
 * m_ammo to -1 and leave m_kind unset; CreateItem sets both. The names of the members and methods
 * are inferred or placeholders. */
class Item {
  public:
    /* The constructor at USA 0x8005F384: builds the model from desc for an empty owner. The weapon
     * files' item factories pass their item model description. The const on desc and its pointer
     * spelling are inferred (the body only forwards the address, which a reference would too). */
    Item(const UnkWeaponModelDesc_8006465C *desc);
    /* The constructor at USA 0x8005F318: builds the model from resourceKey and desc via
     * WeaponModel(int, const UnkWeaponModelDesc_8006465C *) (which passes an empty
     * CharInfo weak_ptr to fn_8006465C). */
    Item(int resourceKey, const UnkWeaponModelDesc_8006465C *desc);
    virtual ~Item();
    /* Weapon::CreateItem passes its ammo to it. The item of the VacuumEgg weapons also changes the
     * size of a part of its model. */
    virtual void SetAmmo(int ammo);
    /* Passes dt to fn_800632A0 of the model (name inferred). */
    virtual void Update(float dt);

    /* The SET_WEAPON gadget's file has the copy of this getter that the linker kept. */
    Kind::Id GetKind() const {
        return m_kind;
    }

    /* Passes the model to fn_800631D0, which sets bit 1 of a flag word of the object it refers to
     * (purpose unknown). */
    void fn_8005F09C();
    /* Passes position and rotation to fn_800632E8 of the model, then 0.0f to fn_800632A0. */
    void fn_8005F274(const Vector3 *position, const UnkRotation3 *rotation);
    /* Transforms inPosition/inRotation by frame 1 relative to frame 0 of m_model into
     * outPosition/outRotation when m_model is non-null (requiring usable frame-0 storage;
     * WeaponModel::GetFrameMatrix falls back to frame 0 when index 1 is out of range), or copies
     * inPosition and inRotation directly when m_model is null. Requires non-null pointers (USA
     * 0x8005F0F4). */
    void fn_8005F0F4(Vector3 *outPosition, UnkRotation3 *outRotation, const Vector3 *inPosition,
                     const UnkRotation3 *inRotation);

    /* The weapon model object that the functions at 0x800631D0-0x80063484 work on, as at 0x1C of
     * Weapon::WeaponBase (type inferred from those functions; it is null when not created). */
    /* 0x04 */ WeaponModel *m_model;
    /* 0x08 */ Kind::Id m_kind;
    /* 0x0C */ int m_ammo; /* -1: the kind's default amount */
};
CHECK_SIZEOF(Weapon::Item, 0x10);

} // namespace Weapon

#endif
