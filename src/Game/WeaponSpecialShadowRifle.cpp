/* ShadowRifle (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a gun
 * that requests bullets of its weapon kind at its model's frame 0. The file name and the class's
 * unnamed namespace come from the RTTI name "@unnamed@WeaponSpecialShadowRifle_cpp@::ShadowRifle".
 * The names of the static and non-virtual methods are inferred from the code. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/MetersToUnits.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponGunBase.h"
#include "Game/WeaponItem.h"
#include "Game/fn_8005E418.h"
#include "Game/ResourceRequest.h"
#include "Game/WeaponSpecialInitialize.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

/* The weapon kind of the shadow rifle, passed to WeaponGunBase and fn_8005B760. Shoot and ShootAt
 * pass the weapon's kind to fn_80051C34 as the bullet kind, so the kind that the two hooks
 * below pass to fn_80051CC8 and fn_80051C80 is written with the same constant (inferred). */
const int kShadowRifleKind = 0x43;

class ShadowRifle : public Weapon::WeaponGunBase {
  public:
    ShadowRifle(const boost::weak_ptr<CharInfo> &owner);
    virtual ~ShadowRifle();
    /* Also passes position and rotation to fn_800632E8 of the model. */
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    /* Also passes dt to fn_800632A0 of the model. */
    virtual void Update(float dt);
    /* Pass the bullet parameters that fn_80069424 (Shoot) or fn_80069298 (ShootAt) builds at the
     * model's frame 0 to fn_80051C34 with m_kind as the bullet kind, call
     * PlayShotEffects, add 1 to field_0x38 and return 0.25. */
    virtual float Shoot(const Vector3 &arg);
    virtual float ShootAt(const Vector3 &arg, const Vector3 &target);

    /* The functions of the weapon kind's description. */
    static Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem();

    /* Passes sound 0xE030 at the position of the model's frame 0 to AudioManager::Play and creates
     * effect 0x27D at that frame's matrix with fn_8005E418. */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF(ShadowRifle, 0x3C);

const char *ShadowRifle::s_name = "ShadowRifle";

/* The model descriptions of the weapon and of its item (placeholder names, see WeaponModel.h). */
const UnkWeaponModelSubPart_80063828 s_partNumbers[1] = {{0x76, 0, 0}};

const UnkWeaponModelPart_8006465C s_weaponParts[4] = {
    {-1, 0x2328, 0x50, -1, 0, 0},
    {0x3E8, -1, 0x52, -1, 0, 0},
    {0x3E8, -1, 0x53, -1, 0, 0},
    {0x3E9, -1, 0x51, 0x65, s_partNumbers, 1},
};

const int s_weaponNumbers[1] = {0x2329};

const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 4, s_weaponNumbers, 1};

const UnkWeaponModelPart_8006465C s_itemParts[4] = {
    {-1, 0x801, 0x50, -1, 0, 0},
    {0x3E8, -1, 0x52, -1, 0, 0},
    {0x3E8, -1, 0x53, -1, 0, 0},
    {0x3E9, -1, 0x51, 0x65, s_partNumbers, 1},
};

const int s_itemNumbers[2] = {0x2328, 0x801};

const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 4, s_itemNumbers, 2};

/* inline: the original has no out-of-line constructor; Create expands it. */
inline ShadowRifle::ShadowRifle(const boost::weak_ptr<CharInfo> &owner)
    : Weapon::WeaponGunBase(owner, kShadowRifleKind) {
    field_0x1C = new WeaponModel(owner, &s_weaponModel);
}

ShadowRifle::~ShadowRifle() {
    delete field_0x1C;
}

void ShadowRifle::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    Weapon::WeaponGunBase::fn_8005CFF0(position, rotation);
    field_0x1C->fn_800632E8(position, rotation);
}

void ShadowRifle::Update(float dt) {
    Weapon::WeaponGunBase::Update(dt);
    field_0x1C->fn_800632A0(dt);
}

float ShadowRifle::Shoot(const Vector3 &arg) {
    fn_80051C34(m_kind, fn_80069424(this, field_0x1C->GetFrameMatrix(0), arg));
    PlayShotEffects();
    fn_8005EB94(1);
    return 0.25f;
}

float ShadowRifle::ShootAt(const Vector3 &arg, const Vector3 &target) {
    fn_80051C34(m_kind, fn_80069298(this, field_0x1C->GetFrameMatrix(0), arg, target));
    PlayShotEffects();
    fn_8005EB94(1);
    return 0.25f;
}

void ShadowRifle::PlayShotEffects() {
    /* Matching workaround: the frame's matrix is a named local. The original copies the pointer
     * that WeaponModel::GetFrameMatrix returns to r0 before it sets up the GetTranslation call
     * (0x80276F74, USA (GUPE8P)), as MWCC does for a named variable; passing the call's result
     * directly, also through an inline helper, moves it straight to r4 and gives 156 bytes against
     * 160 (measured). The second WeaponModel::GetFrameMatrix result below goes straight to r4 in
     * the original (0x80276FC0). Whether the original names the pointer is not known. Revisit when
     * another form with the same code is found. */
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(0xE030, &position, 0, SE_OPTION_POSITION, 0, 0);
    fn_8005E418(field_0x1C->GetFrameMatrix(0), 0x27D, m_owner);
}

} // namespace

namespace WeaponSpecialShadowRifle {

/* Passes the six numbers of the model descriptions' parts (field_0x8 of each part, field_0xC of the
 * last one and the first word of the sub-part record) to RequestResourceByIndex, the bullet kind to
 * fn_80051CC8 and the weapon kind to fn_8005B760. Apart from the name it prints first,
 * Weapon::HeavyShot::Initialize makes the same calls for its numbers and kinds; that this is the
 * shadow rifle's load hook is inferred from that. WeaponSpecial::Initialize calls it after five
 * other functions. */
void Initialize() {
    RequestResourceByIndex(0x50, REQUEST_FILE);
    RequestResourceByIndex(0x52, REQUEST_FILE);
    RequestResourceByIndex(0x53, REQUEST_FILE);
    RequestResourceByIndex(0x51, REQUEST_FILE);
    RequestResourceByIndex(0x65, REQUEST_FILE);
    RequestResourceByIndex(0x76, REQUEST_FILE);
    fn_80051CC8(kShadowRifleKind);
    fn_8005B760(kShadowRifleKind);
}

/* Passes the bullet kind to fn_80051C80, as Weapon::HeavyShot::Finalize does for its kind; that
 * this is the unload hook is inferred from that. WeaponSpecial::Finalize calls it after five other
 * functions. */
void Finalize() {
    fn_80051C80(kShadowRifleKind);
}

} // namespace WeaponSpecialShadowRifle

namespace {

Weapon::WeaponBase *ShadowRifle::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new ShadowRifle(owner);
}

Weapon::Item *ShadowRifle::CreateItem() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

/* The shadow rifle's weapon kind description (layout in WeaponItem.h). The first word of the record
 * of weapon kind 0x43 in the weapon table at 0x8051DF38 (the word at 0x8051E368, USA (GUPE8P))
 * points to it. */
UnkWeaponDescription_8005B9D4 lbl_8054D518 = {
    ShadowRifle::s_name,
    ShadowRifle::Create,
    ShadowRifle::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    0x14,
    3,
    0x2002,
    0.0f,
    0.0f,
    0.0f,
};
