/* Splitter (class name from RTTI, with Weapon::WeaponLaserBase as its direct base). The file name
 * and unnamed namespace come from the RTTI name "@unnamed@WeaponSplitter_cpp@::Splitter".
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponFile.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponItem.h"
#include "Game/Weapon/WeaponLaserBase.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cstdio>

namespace {

class Splitter : public Weapon::WeaponLaserBase {
  public:
    Splitter(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc);
    virtual ~Splitter();
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    virtual void Update(float dt);
    virtual float Shoot(const Vector3 &shooterVelocity);
    virtual float Shoot(const Vector3 &shooterVelocity, const Vector3 &target);

    float Fire(const Weapon::Bullet::BulletParam &params);
    void PlayShotEffects();

    static Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF_GC(Splitter, 0x48);
CHECK_SIZEOF_PS2(Splitter, 0x60);

const char *Splitter::s_name = "Splitter";

const WeaponModelMotionDesc s_motions[1] = {
    {WeaponFile::BKSPLITTERPUMP_ANM_MTN, 0, 0},
};

const WeaponModelPartDesc s_weaponParts[3] = {
    {-1, 0x2328, WeaponFile::BKSPLITTER_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKSPLITTERGLARE_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKSPLITTERPUMP_DFF, WeaponFile::BKSPLITTERPUMP_BON, s_motions, 1},
};

const int s_weaponNodeIds[1] = {0x2329};

const WeaponModelDesc s_weaponModel = {s_weaponParts, 3, s_weaponNodeIds, 1};

const WeaponModelPartDesc s_itemParts[3] = {
    {-1, 0x801, WeaponFile::BKSPLITTER_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKSPLITTERGLARE_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKSPLITTERPUMP_DFF, WeaponFile::BKSPLITTERPUMP_BON, s_motions, 1},
};

const int s_itemNodeIds[2] = {0x2328, 0x801};

const WeaponModelDesc s_itemModel = {s_itemParts, 3, s_itemNodeIds, 2};

Splitter::Splitter(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc)
    : Weapon::WeaponLaserBase(owner, Weapon::Kind::Splitter) {
    m_type = Weapon::Type::Laser;
    m_model = new WeaponModel(owner, modelDesc);
}

Splitter::~Splitter() {
    delete m_model;
}

void Splitter::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    Weapon::WeaponBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void Splitter::Update(float dt) {
    Weapon::WeaponGunBase::Update(dt);
    m_model->Update(dt);
}

/* The two Shoot functions, Fire and PlayShotEffects use the model without a test. */
float Splitter::Shoot(const Vector3 &shooterVelocity) {
    Weapon::Bullet::BulletParam params =
        Weapon::MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity);
    params.m_reflectCallback = m_reflectCallback;
    return Fire(params);
}

float Splitter::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Weapon::Bullet::BulletParam params =
        Weapon::MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target);
    params.m_reflectCallback = m_reflectCallback;
    return Fire(params);
}

float Splitter::Fire(const Weapon::Bullet::BulletParam &params) {
    Weapon::Bullet::Create(Weapon::Kind::Splitter, params);
    PlayShotEffects();
    AddFiredCount(1);
    return -1.0f;
}

void Splitter::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);
    AudioManager::Instance()->Play(SE_WV41_LASERSPLITTER, &position, 0, SE_OPTION_POSITION, 0, 0);
    Weapon::PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_BK_SHOT_SPLITTER, m_owner);
}

void Splitter::Initialize() {
    std::printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::BKSPLITTERPUMP_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKSPLITTER_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKSPLITTERGLARE_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKSPLITTERPUMP_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKSPLITTERPUMP_ANM_MTN, REQUEST_FILE);
    Weapon::Bullet::Initialize(Weapon::Kind::Splitter);
    Weapon::SetAvailable(Weapon::Kind::Splitter);
}

void Splitter::Finalize() {
    std::printf("%s::Finalize\n", s_name);
    Weapon::Bullet::Finalize(Weapon::Kind::Splitter);
}

Weapon::WeaponBase *Splitter::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new Splitter(owner, &s_weaponModel);
}

Weapon::Item *Splitter::CreateItem() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

GadgetTypeInfo g_splitterGadgetTypeInfo = {
    Splitter::s_name, Splitter::Initialize, Splitter::Finalize, 0, 0, 0x80, 0x00F2, 4, 0, 0, 0,
};

Weapon::Description g_splitterDescription = {
    Splitter::s_name,
    Splitter::Create,
    Splitter::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    3,
    SE_WV03_GETWEAPON4,
    0.5f,
    0.4f,
    0.0f,
};
