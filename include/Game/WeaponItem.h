#ifndef GAME_WEAPONITEM_H
#define GAME_WEAPONITEM_H

#include "Game/WeaponKind.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class WeaponModel;
struct WeaponModelDesc;

namespace Weapon {

class WeaponBase;

/* Weapon::Item (class name from RTTI, with no bases): a weapon as an object of the stage, which
 * Weapon::CreateItem creates. The constructors create the model, which the destructor deletes, set
 * m_ammo to -1 and leave m_kind unset; CreateItem sets both. The names of the members and methods
 * are inferred. */
class Item {
  public:
    /* The constructor at USA 0x8005F384: builds the model from desc for an empty owner. The weapon
     * files' item factories pass their item model description. The const on desc and its pointer
     * spelling are inferred (the body only forwards the address, which a reference would too). */
    Item(const WeaponModelDesc *desc);
    /* The constructor at USA 0x8005F318: builds the model from desc with the files of the archive
     * resourceKey. */
    Item(int resourceKey, const WeaponModelDesc *desc);
    virtual ~Item();
    /* Weapon::CreateItem passes its ammo to it. The item of the VacuumEgg weapons also changes the
     * size of a part of its model. */
    virtual void SetAmmo(int ammo);
    /* Advances the model by dt (name inferred). */
    virtual void Update(float dt);

    /* The SET_WEAPON gadget's file has the copy of this getter that the linker kept. */
    Kind::Id GetKind() const {
        return m_kind;
    }

    /* Makes the model blink (name inferred). */
    void StartBlink();
    /* Places the model at once: its frames follow without waiting for the next Update (name
     * inferred). */
    void SetTransform(const Vector3 *position, const UnkRotation3 *rotation);
    /* Returns the transform that puts the grip of the item's model (its first frame, node 0x2328)
     * at inPosition and inRotation. The model has to stand at the origin when this is called.
     * Without a model the transform is copied (name inferred; USA 0x8005F0F4). */
    void GetTransformFromGrip(Vector3 *outPosition, UnkRotation3 *outRotation,
                              const Vector3 *inPosition, const UnkRotation3 *inRotation);

    /* The weapon model object as at 0x1C of Weapon::WeaponBase (type inferred from those functions;
     * it is null when not created). */
    /* 0x04 */ WeaponModel *m_model;
    /* 0x08 */ Kind::Id m_kind;
    /* 0x0C */ int m_ammo; /* -1: the kind's default amount */
};
CHECK_SIZEOF(Weapon::Item, 0x10);

} // namespace Weapon

#endif
