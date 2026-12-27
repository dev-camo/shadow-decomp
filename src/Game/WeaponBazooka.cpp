/* Weapon::Bazooka (class name from RTTI, with Weapon::WeaponCannonBase as its only direct base): a
 * cannon (Kind::Bazooka). File name inferred from the class. The names of the static and
 * non-virtual methods are inferred from the code. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponCannonBase.h"
#include "Game/Weapon.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponEffect.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

class Bazooka : public WeaponCannonBase {
  public:
    Bazooka(const boost::weak_ptr<CharInfo> &owner);
    virtual ~Bazooka();
    /* Overrides WeaponBase::fn_8005C0DC (which returns false) to return true. */
    virtual bool fn_8005C0DC();
    /* Requests the model's motion 1 (fn_80063258) and plays the sound and the effects of a shot at
     * its frames. */
    virtual void PlayShotEffects();

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::Bazooka, 0x3C);

const char *Bazooka::s_name = "Bazooka";

static const UnkWeaponModelPart_8006465C s_weaponParts[2] = {
    {-1, 0x2328, 0x36, -1, 0, 0},
    {0x233C, -1, 0x37, -1, 0, 0},
};

static const int s_weaponNumbers[2] = {0x2329, 0x2332};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 2, s_weaponNumbers, 2};

static const UnkWeaponModelPart_8006465C s_itemParts[2] = {
    {-1, 0x801, 0x36, -1, 0, 0},
    {0x233C, -1, 0x37, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 2, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline Bazooka::Bazooka(const boost::weak_ptr<CharInfo> &owner)
    : WeaponCannonBase(owner, Kind::Bazooka, &s_weaponModel) {}

void Bazooka::PlayShotEffects() {
    field_0x1C->fn_80063258(1);
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(0x2015, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(field_0x1C->GetFrameMatrix(0), 0xF7, m_owner);
    PlayEffect(field_0x1C->GetFrameMatrix(1), 0xFD, m_owner);
}

void Bazooka::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x36, REQUEST_FILE);
    RequestResourceByIndex(0x37, REQUEST_FILE);
    fn_80051CC8(Kind::Bazooka);
    SetAvailable(Kind::Bazooka);
}

void Bazooka::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(Kind::Bazooka);
}

WeaponBase *Bazooka::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new Bazooka(owner);
}

Item *Bazooka::CreateItem() {
    return new Item(&s_itemModel);
}

bool Bazooka::fn_8005C0DC() {
    return true;
}

Bazooka::~Bazooka() {}

} // namespace Weapon

/* The gadget type descriptor for "Bazooka" (name inferred; USA 0x8051E660). */
GadgetTypeInfo g_bazookaGadgetTypeInfo = {
    Weapon::Bazooka::s_name,
    Weapon::Bazooka::Initialize,
    Weapon::Bazooka::Finalize,
    0,
    0,
    0x80,
    0xDD,
    4,
    0,
    0,
    0,
};

Weapon::Description g_bazookaDescription = {
    Weapon::Bazooka::s_name,
    Weapon::Bazooka::Create,
    Weapon::Bazooka::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    6,
    1,
    0x2002,
    1.0f,
    1.0f,
    1.0f,
};
