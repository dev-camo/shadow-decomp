/* Weapon::FlashShot (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a
 * gun (Kind::FlashShot). File name inferred from the class. The names of the static and non-virtual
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

class FlashShot : public WeaponGunBase {
  public:
    FlashShot(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc);
    virtual ~FlashShot();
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
CHECK_SIZEOF_GC(Weapon::FlashShot, 0x3C);
CHECK_SIZEOF_PS2(Weapon::FlashShot, 0x50);

const char *FlashShot::s_name = "FlashShot";

static const WeaponModelMotionDesc s_motions[1] = {
    {WeaponFile::BKGUN01CORE_ANM_MTN, 0, 0},
};

static const WeaponModelPartDesc s_weaponParts[3] = {
    {-1, 0x2328, WeaponFile::BKGUN01_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKGUN01CORE_DFF, WeaponFile::BKGUN01CORE_BON, s_motions, 1},
    {0x251C, -1, WeaponFile::BKGUN01LIGHT_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[1] = {0x2329};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 3, s_weaponNodeIds, 1};

static const WeaponModelPartDesc s_itemParts[3] = {
    {-1, 0x801, WeaponFile::BKGUN01_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKGUN01CORE_DFF, WeaponFile::BKGUN01CORE_BON, s_motions, 1},
    {0x251C, -1, WeaponFile::BKGUN01LIGHT_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 3, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. The parameters are those
 * of the North American Xbox release, which has it as a function (0x2661F0). */
inline FlashShot::FlashShot(const boost::weak_ptr<CharInfo> &owner,
                            const WeaponModelDesc *modelDesc)
    : WeaponGunBase(owner, Kind::FlashShot) {
    m_model = new WeaponModel(owner, modelDesc);
}

FlashShot::~FlashShot() {
    delete m_model;
}

void FlashShot::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponGunBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void FlashShot::Update(float dt) {
    WeaponGunBase::Update(dt);
    m_model->Update(dt);
}

float FlashShot::Shoot(const Vector3 &shooterVelocity) {
    Bullet::Create(Kind::FlashShot,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity));
    PlayShotEffects();
    AddFiredCount(1);
    return 1.0f / 12.0f;
}

float FlashShot::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Bullet::Create(Kind::FlashShot,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target));
    PlayShotEffects();
    AddFiredCount(1);
    return 1.0f / 12.0f;
}

void FlashShot::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV16_FLASHSHOT, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_BK_GUN01, m_owner);
}

void FlashShot::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::BKGUN01_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKGUN01CORE_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKGUN01LIGHT_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKGUN01CORE_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKGUN01CORE_ANM_MTN, REQUEST_FILE);
    Bullet::Initialize(Kind::FlashShot);
    SetAvailable(Kind::FlashShot);
}

void FlashShot::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::FlashShot);
}

WeaponBase *FlashShot::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new FlashShot(owner, &s_weaponModel);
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

Weapon::Description g_flashShotDescription = {
    Weapon::FlashShot::s_name,
    Weapon::FlashShot::Create,
    Weapon::FlashShot::CreateItem,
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
