/* ShadowRifle (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a gun
 * that requests bullets of its weapon kind at its model's frame 0. The file name and the class's
 * unnamed namespace come from the RTTI name "@unnamed@WeaponSpecialShadowRifle_cpp@::ShadowRifle".
 * The names of the static and non-virtual methods are inferred from the code. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/WeaponGunBase.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Weapon/WeaponSpecial.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

class ShadowRifle : public Weapon::WeaponGunBase {
  public:
    ShadowRifle(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc);
    virtual ~ShadowRifle();
    /* Also places the model. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Also advances the model. */
    virtual void Update(float dt);
    /* Shoot a bullet from the model's frame 0, straight ahead or at target, call PlayShotEffects,
     * add 1 to m_firedCount and return 0.25. */
    virtual float Shoot(const Vector3 &shooterVelocity);
    virtual float Shoot(const Vector3 &shooterVelocity, const Vector3 &target);

    /* The functions of the weapon kind's description. */
    static Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem();

    /* Plays the sound and the effect of a shot at the model's frame 0. */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF_GC(ShadowRifle, 0x3C);
CHECK_SIZEOF_PS2(ShadowRifle, 0x50);

const char *ShadowRifle::s_name = "ShadowRifle";

/* The model descriptions of the weapon and of its item. */
const WeaponModelMotionDesc s_motions[1] = {{WeaponFile::SPCLSHADOWGUNCORE_ANM_MTN, 0, 0}};

const WeaponModelPartDesc s_weaponParts[4] = {
    {-1, 0x2328, WeaponFile::SPCLSHADOWGUN_DFF, -1, 0, 0},
    {0x3E8, -1, WeaponFile::SPCLSHADOWGUNLIGHT_DFF, -1, 0, 0},
    {0x3E8, -1, WeaponFile::SPCLSHADOWGUNMZL_DFF, -1, 0, 0},
    {0x3E9, -1, WeaponFile::SPCLSHADOWGUNCORE_DFF, WeaponFile::SPCLSHADOWGUNCORE_BON, s_motions, 1},
};

const int s_weaponNodeIds[1] = {0x2329};

const WeaponModelDesc s_weaponModel = {s_weaponParts, 4, s_weaponNodeIds, 1};

const WeaponModelPartDesc s_itemParts[4] = {
    {-1, 0x801, WeaponFile::SPCLSHADOWGUN_DFF, -1, 0, 0},
    {0x3E8, -1, WeaponFile::SPCLSHADOWGUNLIGHT_DFF, -1, 0, 0},
    {0x3E8, -1, WeaponFile::SPCLSHADOWGUNMZL_DFF, -1, 0, 0},
    {0x3E9, -1, WeaponFile::SPCLSHADOWGUNCORE_DFF, WeaponFile::SPCLSHADOWGUNCORE_BON, s_motions, 1},
};

const int s_itemNodeIds[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModel = {s_itemParts, 4, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. The parameters are those
 * of the North American Xbox release, which has it as a function (0x26CD90). */
inline ShadowRifle::ShadowRifle(const boost::weak_ptr<CharInfo> &owner,
                                const WeaponModelDesc *modelDesc)
    : Weapon::WeaponGunBase(owner, Weapon::Kind::ShadowRifle) {
    m_model = new WeaponModel(owner, modelDesc);
}

ShadowRifle::~ShadowRifle() {
    delete m_model;
}

void ShadowRifle::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    Weapon::WeaponGunBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void ShadowRifle::Update(float dt) {
    Weapon::WeaponGunBase::Update(dt);
    m_model->Update(dt);
}

float ShadowRifle::Shoot(const Vector3 &shooterVelocity) {
    Weapon::Bullet::Create(
        m_kind, Weapon::MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity));
    PlayShotEffects();
    AddFiredCount(1);
    return 0.25f;
}

float ShadowRifle::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Weapon::Bullet::Create(
        m_kind, Weapon::MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target));
    PlayShotEffects();
    AddFiredCount(1);
    return 0.25f;
}

void ShadowRifle::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_SY48_SHADOWGUN, &position, 0, SE_OPTION_POSITION, 0, 0);
    Weapon::PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_SPCL_SHADOW_SHOT, m_owner);
}

} // namespace

namespace WeaponSpecialShadowRifle {

/* Requests the six files that the model descriptions name, initializes the bullets and makes the
 * kind available. That this is the shadow rifle's load hook is inferred from
 * Weapon::HeavyShot::Initialize, which also makes these calls. WeaponSpecial::Initialize calls
 * it. */
void Initialize() {
    RequestResourceByIndex(WeaponFile::SPCLSHADOWGUN_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::SPCLSHADOWGUNLIGHT_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::SPCLSHADOWGUNMZL_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::SPCLSHADOWGUNCORE_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::SPCLSHADOWGUNCORE_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::SPCLSHADOWGUNCORE_ANM_MTN, REQUEST_FILE);
    Weapon::Bullet::Initialize(Weapon::Kind::ShadowRifle);
    Weapon::SetAvailable(Weapon::Kind::ShadowRifle);
}

/* Finalizes the bullets. That this is the unload hook is inferred from Weapon::HeavyShot::Finalize,
 * which also does that. WeaponSpecial::Finalize calls it. */
void Finalize() {
    Weapon::Bullet::Finalize(Weapon::Kind::ShadowRifle);
}

} // namespace WeaponSpecialShadowRifle

namespace {

Weapon::WeaponBase *ShadowRifle::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new ShadowRifle(owner, &s_weaponModel);
}

Weapon::Item *ShadowRifle::CreateItem() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

Weapon::Description g_shadowRifleDescription = {
    ShadowRifle::s_name,
    ShadowRifle::Create,
    ShadowRifle::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    3,
    SE_WV02_GETWEAPON3,
    0.0f,
    0.0f,
    0.0f,
};
