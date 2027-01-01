/* Weapon::RingShot (class name from RTTI, with Weapon::WeaponGunBase as its only direct base): a
 * gun (Kind::RingShot). File name inferred from the class. The names of the static and non-virtual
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
#include "Game/System/VariableEditor.h"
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

class RingShot : public WeaponGunBase {
  public:
    RingShot(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc);
    virtual ~RingShot();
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
CHECK_SIZEOF_GC(Weapon::RingShot, 0x3C);
CHECK_SIZEOF_PS2(Weapon::RingShot, 0x50);

const char *RingShot::s_name = "RingShot";

static const WeaponModelMotionDesc s_ringShotMotions[1] = {
    {WeaponFile::BKGUN02CORE_ANM_MTN, 0, 0},
};

static const WeaponModelPartDesc s_weaponParts[3] = {
    {-1, 0x2328, WeaponFile::BKGUN02_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKGUN02CORE_DFF, WeaponFile::BKGUN02CORE_BON, s_ringShotMotions, 1},
    {0x251C, -1, WeaponFile::BKGUN02LIGHT_DFF, -1, 0, 0},
};

static const int s_weaponNodeIds[1] = {0x2329};

static const WeaponModelDesc s_weaponModel = {s_weaponParts, 3, s_weaponNodeIds, 1};

static const WeaponModelPartDesc s_itemParts[3] = {
    {-1, 0x2328, WeaponFile::BKGUN02_DFF, -1, 0, 0},
    {0x251C, -1, WeaponFile::BKGUN02CORE_DFF, WeaponFile::BKGUN02CORE_BON, s_ringShotMotions, 1},
    {0x251C, -1, WeaponFile::BKGUN02LIGHT_DFF, -1, 0, 0},
};

static const int s_itemNodeIds[2] = {0x2328, 0x801};

static const WeaponModelDesc s_itemModel = {s_itemParts, 3, s_itemNodeIds, 2};

/* inline: the original has no out-of-line constructor; Create expands it. The parameters are those
 * of the North American Xbox release, which has it as a function (0x26B290). */
inline RingShot::RingShot(const boost::weak_ptr<CharInfo> &owner, const WeaponModelDesc *modelDesc)
    : WeaponGunBase(owner, Kind::RingShot) {
    m_model = new WeaponModel(owner, modelDesc);
}

RingShot::~RingShot() {
    delete m_model;
}

void RingShot::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponGunBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
}

void RingShot::Update(float dt) {
    WeaponGunBase::Update(dt);
    m_model->Update(dt);
}

float RingShot::Shoot(const Vector3 &shooterVelocity) {
    Bullet::Create(Kind::RingShot,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity));
    PlayShotEffects();
    AddFiredCount(1);
    return 1.0f;
}

float RingShot::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    Bullet::Create(Kind::RingShot,
                   MakeBulletParam(this, m_model->GetFrameMatrix(0), shooterVelocity, target));
    PlayShotEffects();
    AddFiredCount(1);
    return 1.0f;
}

void RingShot::PlayShotEffects() {
    Matrix34 *matrix = m_model->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);

    AudioManager::Instance()->Play(SE_WV17_RINGSHOT, &position, 0, SE_OPTION_POSITION, 0, 0);
    PlayEffect(m_model->GetFrameMatrix(0), COMMON_EFFECT_BK_SHOT_RING, m_owner);
}

void RingShot::Initialize() {
    printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(WeaponFile::BKGUN02_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKGUN02CORE_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKGUN02LIGHT_DFF, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKGUN02CORE_BON, REQUEST_FILE);
    RequestResourceByIndex(WeaponFile::BKGUN02CORE_ANM_MTN, REQUEST_FILE);
    Bullet::Initialize(Kind::RingShot);
    SetAvailable(Kind::RingShot);
}

/* Matching workaround: stands in for a function that the linker removed. That it was in this file
 * is inferred. VehicleCarMove.cpp has kept the space of VariableBasic<float>'s virtual table (USA
 * (GUPE8P) 0x8053BEA4) without its contents, so an earlier file in the link order had the copy that
 * the linker chose and then dropped. In the E3 2005 prototype (G9SJ8P) four of the earlier files
 * use the class. Three of them (BulletCannon, BulletHoming and WeaponRocketLauncher) keep all of
 * their .data in the released game, and the class is not in it. The fourth is this file: in the
 * prototype, Initialize ends with this code (0x80081604-0x80081680), and 0x800844F4 returns the
 * weapons' group. Revisit if a build that keeps the function turns up. */
void UnkDeadStripped_8006480C(Sonicteam::Gindows::Utility::VariableEditor::VariableGroup *weapons) {
    using namespace Sonicteam::Gindows::Utility::VariableEditor;
    VariableGroup *group = new VariableGroup(RingShot::s_name);
    if (group) {
        weapons->Add(group);
        group->Add(new VariableBasic<float>("ShootReaction", &g_ringShotDescription.shootReaction,
                                            0.0f, 1.0f, 0.0625f));
    }
}

void RingShot::Finalize() {
    printf("%s::Finalize\n", s_name);
    Bullet::Finalize(Kind::RingShot);
}

WeaponBase *RingShot::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new RingShot(owner, &s_weaponModel);
}

Item *RingShot::CreateItem() {
    return new Item(&s_itemModel);
}

} // namespace Weapon

/* The gadget type descriptor for "RingShot" (name inferred; USA 0x8051EDA8). */
GadgetTypeInfo g_ringShotGadgetTypeInfo = {
    Weapon::RingShot::s_name,
    Weapon::RingShot::Initialize,
    Weapon::RingShot::Finalize,
    0,
    0,
    0x80,
    0xD1,
    4,
    0,
    0,
    0,
};

Weapon::Description g_ringShotDescription = {
    Weapon::RingShot::s_name,
    Weapon::RingShot::Create,
    Weapon::RingShot::CreateItem,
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
