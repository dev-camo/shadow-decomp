#ifndef GAME_GADGET_COMMON_SETWEAPON_H
#define GAME_GADGET_COMMON_SETWEAPON_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponKind.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace SetWeapon {

/* SetWeapon::Arms (class name from the RTTI of boost's checked_deleter<SetWeapon::Arms>, which owns
 * it through shared pointers): a weapon item lying in the stage with the model of SETWEAPON.BIN and
 * a character info whose command handler sends the character that uses it a command for the weapon
 * (see OnCommand). Member names and method names are inferred from the code. */
class Arms {
  public:
    /* Flag bits (names inferred). */
    enum Flag {
        FLAG_TAKEN = 0, /* used up: OnCommand has sent the command for the weapon */
        /* UpdateModels leaves the item where it is. WeaponTask::PutDown sets it: its item lies
         * where it has fallen (see ScatteringWeapon). */
        FLAG_KEEP_ITEM_PLACE = 1
    };

    /* flag is a Flag to set at once, or 0 for none. */
    Arms(const boost::shared_ptr<Weapon::Item> &item, u32 flag);
    ~Arms();

    /* Moves the character info and updates the models (name inferred). rotation is not const:
     * the original loads each of its components only after storing the previous one, as this
     * compiler does when the stores may change the source. */
    void SetTransform(const Vector3 *position, Angle3 *rotation);
    /* Places the model at the character info, and the item 5 units above it unless
     * FLAG_KEEP_ITEM_PLACE is set (name inferred). */
    void UpdateModels();
    /* Advances the model and the item by dt (name inferred). */
    void Update(float dt);
    /* Returns GadgetUtility::IsFarFromCameras of the character info's position (name inferred):
     * false when the squared distance to the camera, or also to the second one while
     * g_gameState.currentStage.isTwoPlayer is set, is below squaredDistance. */
    bool IsFarFromCameras(float squaredDistance);
    /* Makes the item blink when there is one; WeaponTask calls it once, when its time falls to 3
     * seconds (name inferred). */
    void StartBlink();
    /* The command handler of the character info (name inferred): on a UseCommand, while FLAG_TAKEN
     * is clear, there is an item and the command's user still exists, sends the user a
     * Player::AddWeaponCommand with the item's kind and ammunition, calls the model's
     * DisableCollisionSetting with 0 when there is a model, and sets FLAG_TAKEN. */
    void OnCommand(CharCommand &command);

    /* Whether the item has been used up (name inferred). */
    bool IsTaken() const {
        return m_flags.Test(FLAG_TAKEN);
    }

    /* 0x00 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x10 */ boost::shared_ptr<Weapon::Item> m_item;
    /* 0x18 */ BitSet32 m_flags; /* Flag bits */
};
CHECK_SIZEOF(SetWeapon::Arms, 0x1C);

/* SetWeapon::WeaponTask (class name from RTTI, with Task as its only base): the task that keeps a
 * weapon lying in the stage for 30 seconds (behaviour inferred). It finishes when the time runs out
 * or, while it has arms, when their IsFarFromCameras(1000000.0f) is true (no camera is closer than
 * 1000 units) or, failing that, when their IsTaken is true. Member names are inferred from the
 * code. */
class WeaponTask : public Task {
  public:
    /* Flag bits (names inferred). Nothing uses bits 0 and 1. */
    enum Flag {
        FLAG_FINISH = 2, /* this update finishes the task */
        FLAG_ENDING = 3, /* set from 3 seconds before the end */
        FLAG_BLINKING = 4
    };

    WeaponTask(Task *parent, boost::shared_ptr<Arms> arms);
    virtual ~WeaponTask();
    virtual void Update(float dt);

    /* Both create a task under the Gadget root that keeps the weapon where they put it (names and
     * their place in this class inferred). */

    /* Puts item down at position, turned towards direction (behaviour inferred).
     * ScatteringWeapon::PutDown passes the item it holds. */
    static void PutDown(const boost::shared_ptr<Weapon::Item> &item, const Vector3 *position,
                        const Vector3 *direction);
    /* Creates an item of the kind on the ground below position (the nearest hit within 1000 units
     * straight down, or position itself), with the given rotation; does nothing more when
     * Weapon::CreateItem returns no item (behaviour inferred). A breaking active stone statue
     * passes Weapon::Kind::BlackSword, its position and its rotation; Stick::Stick::UpdateBody
     * calls it twice as well (USA (GUPE8P) 0x80122900 and 0x8012296C). rotation is passed on to
     * Arms::SetTransform. */
    static void CreateOnGround(Weapon::Kind::Id kind, const Vector3 *position, Angle3 *rotation);

    static const char *s_name;

    /* 0x28 */ boost::shared_ptr<Arms> m_arms;
    /* 0x30 */ float m_timer;    /* seconds left */
    /* 0x34 */ BitSet32 m_flags; /* Flag bits */
};
CHECK_SIZEOF(SetWeapon::WeaponTask, 0x38);

/* SetWeapon::SetWeaponTask (class name from RTTI; the gadget's descriptor is "SET_WEAPON"): the
 * gadget that places a weapon of the kind its "weapon" parameter selects. Member names and the
 * names of the non-virtual methods are inferred from the code. */
class SetWeaponTask : public Gadget {
  public:
    SetWeaponTask(Task *parent, SetAdapter *owner);
    virtual ~SetWeaponTask();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests SETWEAPON.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, rotation and weapon kind from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Moves the weapon to the character info's position and rotation (name inferred). */
    void UpdateArms();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<Arms> m_arms;
    /* Holds the weapon's position and rotation (m_position, m_rotation), which ReadOwner fills
     * and UpdateArms passes on. */
    /* 0x38 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x40 */ Weapon::Kind::Id m_weaponParam; /* the "weapon" parameter */
    /* 0x44 */ Weapon::Kind::Id m_weaponKind;  /* m_weaponParam as last read */
};
CHECK_SIZEOF(SetWeapon::SetWeaponTask, 0x48);

} // namespace SetWeapon

#endif
