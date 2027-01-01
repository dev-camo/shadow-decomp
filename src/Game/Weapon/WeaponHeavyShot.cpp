/* Weapon::HeavyShot (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a
 * gun that requests bullets of its kind at its model's frame 0. File name inferred from the class.
 * The names of the static and non-virtual methods are inferred from the code. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/WeaponGunBase.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {

class HeavyShot : public WeaponGunBase {
  public:
    HeavyShot(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc);
    virtual ~HeavyShot();
    /* Also places the model. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Also advances the model. */
    virtual void Update(float dt);
    /* Shoot a bullet from the model's frame 0, straight ahead or at target, call PlayShotEffects,
     * add 1 to m_firedCount and return 0.125. */
    virtual float Shoot(const Vector3 &shooterVelocity);
    virtual float Shoot(const Vector3 &shooterVelocity, const Vector3 &target);

    /* The functions of the weapon kind's description and descriptor. Initialize and Finalize
     * print "<s_name>::Initialize" and "<s_name>::Finalize". */
    static WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Item *CreateItem();
    static void Finalize();
    static void Initialize();

    /* Plays the sound and the effect of a shot at the model's frame 0. */
    void PlayShotEffects();

    static const char *s_name;
};
CHECK_SIZEOF_GC(Weapon::HeavyShot, 0x3C);
CHECK_SIZEOF_PS2(Weapon::HeavyShot, 0x50);

const char *HeavyShot::s_name = "HeavyShot";

/* The model descriptions of the weapon and of its item. */
static const WeaponModelMotionDesc s_motions[1] = {{WeaponFile::BKUN03CORE_ANM_MTN, 0, 0}};

static const WeaponModelPartDesc s_weaponParts[2] = {
    {-1, 0x2328, WeaponFile::BKGUN03_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKUN03CORE_DFF, WeaponFile::BKUN03CORE_BON, s_motions, 1},
};

static const int s_weaponNodeIds[1] = {0x2329};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 2, s_weaponNodeIds, 1};

static const WeaponModelPartDesc s_itemParts[2] = {
    {-1, 0x801, WeaponFile::BKGUN03_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKUN03CORE_DFF, WeaponFile::BKUN03CORE_BON, s_motions, 1},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 2, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. The parameters are those
 * of the North American Xbox release, which has it as a function (0x266C20). */
inline HeavyShot::HeavyShot(const boost::weak_ptr<CharInfo> &owner,
                            const WeaponModelDesc *modelDesc)
    : WeaponGunBase(owner, Kind::HeavyShot) {
    m_model = new WeaponModel(owner, modelDesc);
}

HeavyShot::~HeavyShot() {
    delete m_model;
}

void HeavyShot::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponGunBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void HeavyShot::Update(float dt) {
    WeaponGunBase::Update(dt);
    m_model->Update(dt);
}

float HeavyShot::Shoot(const Vector3 &shooterVelocity) {
    Bullet::Create(Kind::HeavyShot,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity));
    PlayShotEffects();
    AddFiredCount(1);
    return 0.125f;
}

float HeavyShot::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Bullet::Create(Kind::HeavyShot,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target));
    PlayShotEffects();
    AddFiredCount(1);
    return 0.125f;
}

void HeavyShot::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV18_HEAVYSHOT, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_BK_GUN03, m_owner);
}

void HeavyShot::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::BKGUN03_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKUN03CORE_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKUN03CORE_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKUN03CORE_ANM_MTN, REQUEST_FILE);
    Bullet::Initialize(Kind::HeavyShot);
    SetAvailable(Kind::HeavyShot);
}

void HeavyShot::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::HeavyShot);
}

WeaponBase *HeavyShot::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new HeavyShot(owner, &s_weaponModel);
}

Item *HeavyShot::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

GadgetTypeInfo g_heavyShotGadgetTypeInfo = {
    Weapon::HeavyShot::s_name,
    Weapon::HeavyShot::Initialize,
    Weapon::HeavyShot::Finalize,
    0,
    0,
    0x80,
    0xD2,
    4,
    0,
    0,
    0,
};

Weapon::Description g_heavyShotDescription = {
    Weapon::HeavyShot::s_name,
    Weapon::HeavyShot::Create,
    Weapon::HeavyShot::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    30,
    3,
    SE_WV03_GETWEAPON4,
    0.0f,
    0.2f,
    0.0f,
};
