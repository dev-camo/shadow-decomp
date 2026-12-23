#ifndef GAME_WEAPONITEM_H
#define GAME_WEAPONITEM_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class UnkWeaponModel_800631FC;
struct UnkWeaponModelDesc_8006465C;

namespace Weapon {

class WeaponBase;

/* Weapon::Item (class name from RTTI, with no bases): a weapon as an object of the stage, which the
 * weapon type table's records create. Its constructors (USA 0x8005F318, 0x8005F384) store the
 * vtable, allocate the 4-byte model object at 0x4 (owned and deleted by ~Item), leave m_type at
 * 0x8 uninitialized (stored by fn_8005B9D4), and set field_0xC to -1. Method names are placeholders
 * or inferred from the bodies. */
class Item {
  public:
    /* The constructor at USA 0x8005F384: builds the model from desc for an empty owner. The weapon
     * files' item factories pass their item model description. The const on desc and its pointer
     * spelling are inferred (the body only forwards the address, which a reference would too). */
    Item(const UnkWeaponModelDesc_8006465C *desc);
    /* The constructor at USA 0x8005F318: builds the model from resourceKey and desc via
     * UnkWeaponModel_800631FC(int, const UnkWeaponModelDesc_8006465C *) (which passes an empty
     * CharInfo weak_ptr to fn_8006465C). */
    Item(int resourceKey, const UnkWeaponModelDesc_8006465C *desc);
    virtual ~Item();
    /* Stores value at 0xC (the type table's creator passes its second argument here). */
    virtual void fn_8005BBEC(int value);
    /* Passes dt to fn_800632A0 of the model (name inferred). */
    virtual void Update(float dt);

    /* The weapon type (name inferred from the creator, which stores the type it was asked for).
     * The SET_WEAPON gadget's file has the copy of this getter that the linker kept. */
    int GetType() const {
        return m_type;
    }

    /* Passes the model to fn_800631D0, which sets bit 1 of a flag word of the object it refers to
     * (purpose unknown). */
    void fn_8005F09C();
    /* Passes position and rotation to fn_800632E8 of the model, then 0.0f to fn_800632A0. */
    void fn_8005F274(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* Transforms inPosition/inRotation by frame 1 relative to frame 0 of m_model into
     * outPosition/outRotation when m_model is non-null (requiring usable frame-0 storage;
     * fn_80063234 falls back to frame 0 when index 1 is out of range), or copies inPosition and
     * inRotation directly when m_model is null. Requires non-null pointers (USA 0x8005F0F4). */
    void fn_8005F0F4(Fn8040Vector3 *outPosition, UnkRotation3 *outRotation,
                     const Fn8040Vector3 *inPosition, const UnkRotation3 *inRotation);

    /* The weapon model object that the functions at 0x800631D0-0x80063484 work on, as at 0x1C of
     * Weapon::WeaponBase (type inferred from those functions; it is null when not created). */
    /* 0x04 */ UnkWeaponModel_800631FC *m_model;
    /* 0x08 */ int m_type;
    /* 0x0C */ int field_0xC;
};
CHECK_SIZEOF(Weapon::Item, 0x10);

} // namespace Weapon

/* The weapon type table: sixteen-byte records whose first word points to the type's description
 * and whose byte at 0x4 is a flag (placeholder names; behaviour inferred from the bodies). */
extern "C" {
/* Creates the weapon item of the type with the description's factory, stores the type in it, passes
 * arg1 to its fn_8005BBEC and returns it, or an empty pointer when the type is not available. */
boost::shared_ptr<Weapon::Item> fn_8005B9D4(int type, int arg1);
/* Reads the type's entry of the 0x48-entry description table without a range check (type must be
 * 0 to 0x47), then passes matrix to the function at 0xC of the description when the description
 * and that function are set (behaviour from its body). The reference is inferred: the BatteryArmy
 * vehicle passes the matrix that fn_800635A4 returns straight to it (USA (GUPE8P)
 * 0x800E9034-0x800E9040). Storing that result in a named matrix variable first adds a copy
 * (fn_8040C148) and 0x30 bytes of stack frame that the original does not have (measured with
 * that named variable). */
void fn_8005B84C(int type, const Fn8040Matrix34 &matrix);
/* Creates the weapon of the type for owner with the description's function at 0x4 and returns
 * it, or an empty pointer when the type's flag byte is clear or the type has no description or no
 * such function (behaviour from its body; the owner's const reference is inferred, the body passes
 * its address on). It indexes the table without a range check. */
boost::shared_ptr<Weapon::WeaponBase> fn_8005BBF4(const boost::weak_ptr<CharInfo> &owner, int type);
/* Returns the type's flag byte. */
bool fn_8005BF14(int type);
/* Returns the byte at 0xC of the type's record (behaviour from its body; the meaning and the bool
 * result are inferred). It indexes the 0x48-entry table of 0x10-byte records without a range check,
 * so valid types are 0 through 0x47. */
bool fn_8005B81C(int type);
/* Sets the type's flag byte to 1 (behaviour from its body); the weapon files' load hooks call it
 * for their type. */
void fn_8005B760(int type);
/* Resets every type's availability flag byte to 0 after calling fn_800690E0. */
void fn_8005B77C(void);
/* Returns fn_800690D8(). */
int fn_8005B7FC(void);
/* Returns the int at 0x8 of the type's record (behaviour from its body). */
int fn_8005B834(int type);
/* Returns the float at 0x24 of the type's description, or 0.0f when the type has none. */
float fn_8005B92C(int type);
/* Returns the low 16 bits of the int at 0x20 of the type's description, or 0xFFFF when none. */
unsigned short fn_8005B954(int type);
/* Returns the int at 0x1C of the type's description, or 0 when the type has none. */
int fn_8005B984(int type);
/* Returns the int at 0x18 of the type's description, or 0 when the type has none. */
int fn_8005B9AC(int type);
/* Returns the name at the start of the type's description, or an empty string when the type has
 * none. */
const char *fn_8005BEEC(int type);
/* Returns the two floats at 0x10 and 0x14 of the type's description, or lbl_805F1358 when the type
 * has none (the SET_WEAPON gadget sizes the weapon's probe with them). */
Fn8040Vector2 fn_8005B898(int type);
/* Returns the float at 0x28 of the type's description, or the float at USA (GUPE8P) 0x805F1E38
 * when the type has none (behaviour from its body). */
float fn_8005B904(int type);
/* Returns the float at 0x2C of the type's description, or the float at USA (GUPE8P) 0x805F1E38
 * when the type has none (behaviour from its body). Indexes the 0x48-entry table without a range
 * check, so valid types are 0 through 0x47. */
float fn_8005B8DC(int type);
}

/* A weapon type's description, which the type table's records point to (placeholder name; the
 * accessors at 0x8005B84C-0x8005B9D4 and fn_8005BEEC read its members, behaviour inferred from
 * their bodies). */
struct UnkWeaponDescription_8005B9D4 {
    /* 0x00 */ const char *name; /* returned by fn_8005BEEC */
    /* Creates the weapon that a character carries: fn_8005BBF4 passes its character-info weak
     * pointer and uses the returned weapon. The gun description at 0x80541E7C has fn_801F3F58
     * here, which constructs its weapon with that owner (behaviour inferred). */
    /* 0x04 */ Weapon::WeaponBase *(*field_0x4)(const boost::weak_ptr<CharInfo> &owner);
    /* 0x08 */ Weapon::Item *(*createItem)(void); /* fn_8005B9D4 creates the type's item with it */
    /* fn_8005B84C passes its second argument to it; the callers pass a matrix (inferred from the
     * matrix rotation one of them applies to it first). */
    /* 0x0C */ void (*field_0xC)(const Fn8040Matrix34 *matrix);
    /* fn_8005B898 returns this float and the next as a Fn8040Vector2. The pair is probably one
     * Fn8040Vector2 member (inferred): the GunBattery and BKBattery descriptions get these two
     * floats from a start-up function and everything else statically. MWCC rejects a brace
     * initialiser for a struct with a member that has a constructor, and a constructor for the
     * whole struct would initialise every member at start-up, so the floats stay separate. */
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ int field_0x18;   /* returned by fn_8005B9AC */
    /* 0x1C */ int field_0x1C;   /* returned by fn_8005B984 */
    /* 0x20 */ int field_0x20;   /* fn_8005B954 returns its low 16 bits */
    /* 0x24 */ float field_0x24; /* returned by fn_8005B92C */
    /* 0x28 */ float field_0x28; /* returned by fn_8005B904 */
    /* 0x2C */ float field_0x2C; /* returned by fn_8005B8DC */
};
CHECK_SIZEOF(UnkWeaponDescription_8005B9D4, 0x30);

extern UnkWeaponDescription_8005B9D4 g_handGunDescription;
extern UnkWeaponDescription_8005B9D4 g_subMachineGunDescription;
extern UnkWeaponDescription_8005B9D4 g_autoRifleDescription;
extern UnkWeaponDescription_8005B9D4 g_antiAircraftRifleDescription;
extern UnkWeaponDescription_8005B9D4 g_vulcanDescription;
extern UnkWeaponDescription_8005B9D4 lbl_80541E7C;
extern UnkWeaponDescription_8005B9D4 g_lightShotDescription;
extern UnkWeaponDescription_8005B9D4 g_flashShotDescription;
extern UnkWeaponDescription_8005B9D4 g_ringShotDescription;
extern UnkWeaponDescription_8005B9D4 lbl_80559E84;
extern UnkWeaponDescription_8005B9D4 g_grenadeDescription;
extern UnkWeaponDescription_8005B9D4 g_bazookaDescription;
extern UnkWeaponDescription_8005B9D4 g_tankCannonDescription;
extern UnkWeaponDescription_8005B9D4 g_blackBarrelDescription;
extern UnkWeaponDescription_8005B9D4 g_bigBarrelDescription;
extern UnkWeaponDescription_8005B9D4 lbl_80541DCC;
extern UnkWeaponDescription_8005B9D4 g_antiTankMissileDescription;
extern UnkWeaponDescription_8005B9D4 g_rocketLauncher4Description;
extern UnkWeaponDescription_8005B9D4 g_rocketLauncher8Description;
extern UnkWeaponDescription_8005B9D4 lbl_8054D0B8;
extern UnkWeaponDescription_8005B9D4 lbl_8054D10C;
extern UnkWeaponDescription_8005B9D4 lbl_8054D160;
extern UnkWeaponDescription_8005B9D4 g_vacuumPodDescription;
extern UnkWeaponDescription_8005B9D4 g_laserRifleDescription;
extern UnkWeaponDescription_8005B9D4 g_splitterDescription;
extern UnkWeaponDescription_8005B9D4 g_reflectorDescription;
extern UnkWeaponDescription_8005B9D4 lbl_80542080;
extern UnkWeaponDescription_8005B9D4 lbl_805420B0;
extern UnkWeaponDescription_8005B9D4 g_SurvivalKnifeDescription;
extern UnkWeaponDescription_8005B9D4 g_blackSwordDescription;
extern UnkWeaponDescription_8005B9D4 lbl_80559DD4;
extern UnkWeaponDescription_8005B9D4 g_EggSpearDescription;
extern UnkWeaponDescription_8005B9D4 g_Stick0100Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0200Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0201Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0202Description;
extern UnkWeaponDescription_8005B9D4 g_Torch0300Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0301Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0302Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0400Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0401Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0402Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0403Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0404Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0501Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0502Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0503Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0504Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0600Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0601Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0602Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0603Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0604Description;
extern UnkWeaponDescription_8005B9D4 g_Stick0700Description;
extern UnkWeaponDescription_8005B9D4 lbl_8054D2C0;
extern UnkWeaponDescription_8005B9D4 lbl_8054D2F0;
extern UnkWeaponDescription_8005B9D4 lbl_8054D460;
extern UnkWeaponDescription_8005B9D4 lbl_8054D490;
extern UnkWeaponDescription_8005B9D4 UnkVacuumEgg01Desc_8054D5B0;
extern UnkWeaponDescription_8005B9D4 UnkVacuumEgg02Desc_8054D5E0;
extern UnkWeaponDescription_8005B9D4 lbl_8054D380;
extern UnkWeaponDescription_8005B9D4 lbl_8054D3B0;
extern UnkWeaponDescription_8005B9D4 lbl_8054D200;
extern UnkWeaponDescription_8005B9D4 lbl_8054D230;
extern UnkWeaponDescription_8005B9D4 lbl_8054D518;

#endif
