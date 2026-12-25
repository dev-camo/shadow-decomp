/* Weapon::FlashShot (class name from RTTI, with Weapon::WeaponGunBase as its only direct base):
 * a gun weapon of kind 9. File name inferred from the class. The names of the static and
 * non-virtual methods are inferred from the code. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponGunBase.h"
#include "Game/WeaponItem.h"
#include "Game/fn_8005E418.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

/* The weapon kind and bullet kind of the FlashShot. */
static const int kFlashShotKind = 9;
static const int kFlashShotBulletKind = 9;

class FlashShot : public WeaponGunBase {
  public:
    FlashShot(const boost::weak_ptr<CharInfo> &owner);
    virtual ~FlashShot();
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    /* Forwards field_0x1C unchecked after construction; requires a live model. */
    virtual void Update(float dt);
    /* Fires a bullet from frame 0, plays shot effects, and advances shot state. Requires a live
     * field_0x1C model with usable frame-0 storage and the PlayShotEffects preconditions. */
    virtual float Shoot(const Vector3 &arg);
    /* Fires a targeted bullet from frame 0, plays shot effects, and advances shot state. Requires
     * a live field_0x1C model with usable frame-0 storage and the PlayShotEffects preconditions. */
    virtual float ShootAt(const Vector3 &arg, const Vector3 &target);

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Plays sound 0x2010 at frame 0 (requiring a live sound manager from
     * AudioManager::Instance()) and spawns effect 0x162 at frame 0 through
     * fn_8005E418. Requires a live field_0x1C model with usable frame-0 storage
     * (field_0x1C->GetFrameMatrix(0) is dereferenced by fn_8040FB08). When m_owner is live,
     * fn_8005E418 derives the effect's time-scale float pointer from offset 0x4 of the object at
     * CharInfo::field_0x60 and releases the owner lock before returning; that float storage must
     * remain valid while the effect is updated (an expired owner falls back to global storage). */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF(Weapon::FlashShot, 0x3C);

const char *FlashShot::s_name = "FlashShot";

static const UnkWeaponModelSubPart_80063828 s_subParts[1] = {
    {0x69, 0, 0},
};

static const UnkWeaponModelPart_8006465C s_weaponParts[3] = {
    {-1, 0x2328, 0xD, -1, 0, 0},
    {0x251C, -1, 0xE, 0x5A, s_subParts, 1},
    {0x251C, -1, 0xF, -1, 0, 0},
};

static const int s_weaponNumbers[1] = {0x2329};

static const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 3, s_weaponNumbers, 1};

static const UnkWeaponModelPart_8006465C s_itemParts[3] = {
    {-1, 0x801, 0xD, -1, 0, 0},
    {0x251C, -1, 0xE, 0x5A, s_subParts, 1},
    {0x251C, -1, 0xF, -1, 0, 0},
};

static const int s_itemNumbers[2] = {0x2328, 0x801};

static const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 3, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline FlashShot::FlashShot(const boost::weak_ptr<CharInfo> &owner)
    : WeaponGunBase(owner, kFlashShotKind) {
    field_0x1C = new WeaponModel(owner, &s_weaponModel);
}

FlashShot::~FlashShot() {
    delete field_0x1C;
}

void FlashShot::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponGunBase::fn_8005CFF0(position, rotation);
    field_0x1C->fn_800632E8(position, rotation);
}

void FlashShot::Update(float dt) {
    WeaponGunBase::Update(dt);
    field_0x1C->fn_800632A0(dt);
}

float FlashShot::Shoot(const Vector3 &arg) {
    fn_80051C34(kFlashShotBulletKind, fn_80069424(this, field_0x1C->GetFrameMatrix(0), arg));
    PlayShotEffects();
    fn_8005EB94(1);
    return 1.0f / 12.0f;
}

float FlashShot::ShootAt(const Vector3 &arg, const Vector3 &target) {
    fn_80051C34(kFlashShotBulletKind,
                fn_80069298(this, field_0x1C->GetFrameMatrix(0), arg, target));
    PlayShotEffects();
    fn_8005EB94(1);
    return 1.0f / 12.0f;
}

void FlashShot::PlayShotEffects() {
    /* Matching workaround: the frame's matrix is a named local so MWCC copies
     * WeaponModel::GetFrameMatrix's return value through r0 before setting up fn_8040FB08. Revisit
     * when another form with the same code is found. */
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = fn_8040FB08(matrix);

    AudioManager::Instance()->Play(0x2010, &position, 0, SE_OPTION_POSITION, 0, 0);
    fn_8005E418(field_0x1C->GetFrameMatrix(0), 0x162, m_owner);
}

void FlashShot::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0xD, REQUEST_FILE);
    RequestResourceByIndex(0xE, REQUEST_FILE);
    RequestResourceByIndex(0xF, REQUEST_FILE);
    RequestResourceByIndex(0x5A, REQUEST_FILE);
    RequestResourceByIndex(0x69, REQUEST_FILE);
    fn_80051CC8(kFlashShotBulletKind);
    fn_8005B760(kFlashShotKind);
}

void FlashShot::Finalize() {
    printf("%s::Finalize\n", s_name);
    fn_80051C80(kFlashShotBulletKind);
}

WeaponBase *FlashShot::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new FlashShot(owner);
}

Item *FlashShot::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

/* The gadget type descriptor for "FlashShot" (name inferred; USA 0x8051E9B0). */
GadgetTypeInfo g_flashShotGadgetTypeInfo = {
    Weapon::FlashShot::s_name,
    Weapon::FlashShot::Initialize,
    Weapon::FlashShot::Finalize,
    0,
    0,
    0x80,
    0xD0,
    4,
    0,
    0,
    0,
};

/* The weapon description record for "FlashShot" (name inferred; USA 0x8051E9D4). */
UnkWeaponDescription_8005B9D4 g_flashShotDescription = {
    Weapon::FlashShot::s_name,
    Weapon::FlashShot::Create,
    Weapon::FlashShot::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    0x14,
    3,
    0x2003,
    0.0f,
    0.2f,
    0.0f,
};
