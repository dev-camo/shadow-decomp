/* Weapon::LightShot (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a
 * gun (Kind::LightShot). File name inferred from the class. The names of the static and non-virtual
 * methods are inferred from the code. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include <cstdio>
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/WeaponGunBase.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

class LightShot : public WeaponGunBase {
  public:
    LightShot(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc);
    virtual ~LightShot();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    virtual void Update(float dt);
    virtual float Shoot(const Vector3 &shooterVelocity);
    virtual float Shoot(const Vector3 &shooterVelocity, const Vector3 &target);

    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Plays the sound and the effect of a shot at the model's frame 0. */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF_GC(Weapon::LightShot, 0x3C);
CHECK_SIZEOF_PS2(Weapon::LightShot, 0x50);

const char *LightShot::s_name = "LightShot";

static const WeaponModelMotionDesc s_motions[1] = {
    {WeaponFile::BKGUN00CORE_ANM_MTN, 0, 0},
};

static const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, WeaponFile::BKGUN00_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKGUN00CORE_DFF, WeaponFile::BKGUN00CORE_BON, s_motions, 1},
};

static const int s_weaponNodeIds[1] = {0x2329};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 1};

static const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, WeaponFile::BKGUN00_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKGUN00CORE_DFF, WeaponFile::BKGUN00CORE_BON, s_motions, 1},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. The parameters are those
 * of the North American Xbox release, which has it as a function (0x267840). */
inline LightShot::LightShot(const boost::weak_ptr<CharInfo> &owner,
                            const WeaponModelDesc *modelDesc)
    : WeaponGunBase(owner, Kind::LightShot) {
    m_model = new WeaponModel(owner, modelDesc);
}

LightShot::~LightShot() {
    delete m_model;
}

void LightShot::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponGunBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void LightShot::Update(float dt) {
    WeaponGunBase::Update(dt);
    m_model->Update(dt);
}

float LightShot::Shoot(const Vector3 &shooterVelocity) {
    Bullet::Create(Kind::LightShot,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity));
    PlayShotEffects();
    AddFiredCount(1);
    return 0.5f;
}

float LightShot::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Bullet::Create(Kind::LightShot,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target));
    PlayShotEffects();
    AddFiredCount(1);
    return 0.5f;
}

void LightShot::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV15_LIGHTSHOT, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_BK_GUN00, m_owner);
}

void LightShot::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::BKGUN00_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKGUN00CORE_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKGUN00CORE_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKGUN00CORE_ANM_MTN, REQUEST_FILE);
    Bullet::Initialize(Kind::LightShot);
    SetAvailable(Kind::LightShot);
}

void LightShot::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::LightShot);
}

WeaponBase *LightShot::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new LightShot(owner, &s_weaponModel);
}

Item *LightShot::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

/* The gadget type descriptor for "LightShot" (name inferred; USA 0x8051EC38). */
GadgetTypeInfo g_lightShotGadgetTypeInfo = {
    Weapon::LightShot::s_name,
    Weapon::LightShot::Initialize,
    Weapon::LightShot::Finalize,
    0,
    0,
    0x80,
    0xCF,
    4,
    0,
    0,
    0,
};

Weapon::Description g_lightShotDescription = {
    Weapon::LightShot::s_name,
    Weapon::LightShot::Create,
    Weapon::LightShot::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    3,
    SE_WV03_GETWEAPON4,
    0.0f,
    0.2f,
    0.0f,
};
