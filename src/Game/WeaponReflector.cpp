/* Reflector (class name from RTTI, with Weapon::WeaponLaserBase as its direct base). The file name
 * and unnamed namespace come from the RTTI name "@unnamed@WeaponReflector_cpp@::Reflector".
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/AudioManager.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponLaserBase.h"
#include "Game/fn_8005E418.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cstdio>

namespace {

const int kReflectorKind = 0x1B;

class Reflector : public Weapon::WeaponLaserBase {
  public:
    Reflector(const boost::weak_ptr<CharInfo> &owner, const UnkWeaponModelDesc_8006465C *modelDesc);
    virtual ~Reflector();
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    virtual void Update(float dt);
    virtual float Shoot(const Vector3 &arg);
    virtual float ShootAt(const Vector3 &arg, const Vector3 &target);

    float Fire(const UnkParams_80051D10 &params);
    void PlayShotEffects();

    static Weapon::WeaponBase *Create(const boost::weak_ptr<CharInfo> &owner);
    static Weapon::Item *CreateItem();
    static void Finalize();
    static void Initialize();

    static const char *s_name;
};
CHECK_SIZEOF(Reflector, 0x48);

const char *Reflector::s_name = "Reflector";

const UnkWeaponModelSubPart_80063828 s_subParts[1] = {
    {0x6B, 0, 0},
};

const UnkWeaponModelPart_8006465C s_weaponParts[3] = {
    {-1, 0x2328, 0x14, -1, 0, 0},
    {0x238C, -1, 0x15, -1, 0, 0},
    {0x251C, -1, 0x16, 0x5C, s_subParts, 1},
};

const int s_weaponNumbers[1] = {0x2329};

const UnkWeaponModelDesc_8006465C s_weaponModel = {s_weaponParts, 3, s_weaponNumbers, 1};

const UnkWeaponModelPart_8006465C s_itemParts[3] = {
    {-1, 0x801, 0x14, -1, 0, 0},
    {0x238C, -1, 0x15, -1, 0, 0},
    {0x251C, -1, 0x16, 0x5C, s_subParts, 1},
};

const int s_itemNumbers[2] = {0x2328, 0x801};

const UnkWeaponModelDesc_8006465C s_itemModel = {s_itemParts, 3, s_itemNumbers, 2};

Reflector::Reflector(const boost::weak_ptr<CharInfo> &owner,
                     const UnkWeaponModelDesc_8006465C *modelDesc)
    : Weapon::WeaponLaserBase(owner, kReflectorKind) {
    m_type = Weapon::Type::Laser;
    field_0x1C = new WeaponModel(owner, modelDesc);
}

Reflector::~Reflector() {
    delete field_0x1C;
}

/* fn_8005CFF0 and Update require a non-null field_0x1C (successful model allocation in the
 * constructor); fn_8005CFF0 also requires non-null position and rotation inputs (forwarded to
 * WeaponBase::fn_8005CFF0 and fn_800632E8). */
void Reflector::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    Weapon::WeaponBase::fn_8005CFF0(position, rotation);
    field_0x1C->fn_800632E8(position, rotation);
}

void Reflector::Update(float dt) {
    Weapon::WeaponGunBase::Update(dt);
    field_0x1C->fn_800632A0(dt);
}

/* Shoot, ShootAt, Fire, and PlayShotEffects require a non-null field_0x1C with usable frame 0
 * storage (field_0x1C->GetFrameMatrix(0)), a live audio manager (AudioManager::Play), and valid
 * borrowed time-scale float storage from fn_8005E418(m_owner) for as long as the created effect
 * updates (a live m_owner requires readable storage at field_0x60 + 1; an expired m_owner falls
 * back to global storage at g_gameState.frameTime.playTimeScale). */
float Reflector::Shoot(const Vector3 &arg) {
    UnkParams_80051D10 params = fn_80069424(this, field_0x1C->GetFrameMatrix(0), arg);
    params.field_0x38 = field_0x3C;
    return Fire(params);
}

float Reflector::ShootAt(const Vector3 &arg, const Vector3 &target) {
    UnkParams_80051D10 params = fn_80069298(this, field_0x1C->GetFrameMatrix(0), arg, target);
    params.field_0x38 = field_0x3C;
    return Fire(params);
}

float Reflector::Fire(const UnkParams_80051D10 &params) {
    fn_80051C34(kReflectorKind, params);
    PlayShotEffects();
    fn_8005EB94(1);
    return -1.0f;
}

void Reflector::PlayShotEffects() {
    /* Matching workaround: named matrix local matches the original's mr r0, r3 / mr r4, r0 before
     * fn_8040FB08 (same pattern as WeaponSpecialOmochaoGun.cpp). Revisit when another form with
     * the same code is found. */
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = fn_8040FB08(matrix);
    AudioManager::Instance()->Play(0x202A, &position, 0, SE_OPTION_POSITION, 0, 0);
    fn_8005E418(field_0x1C->GetFrameMatrix(0), 0x1A2, m_owner);
}

void Reflector::Initialize() {
    std::printf("%s::Initialize\n", s_name);
    RequestResourceByIndex(0x5C, REQUEST_FILE);
    RequestResourceByIndex(0x14, REQUEST_FILE);
    RequestResourceByIndex(0x15, REQUEST_FILE);
    RequestResourceByIndex(0x16, REQUEST_FILE);
    RequestResourceByIndex(0x6B, REQUEST_FILE);
    fn_80051CC8(kReflectorKind);
    fn_8005B760(kReflectorKind);
}

void Reflector::Finalize() {
    std::printf("%s::Finalize\n", s_name);
    fn_80051C80(kReflectorKind);
}

Weapon::WeaponBase *Reflector::Create(const boost::weak_ptr<CharInfo> &owner) {
    return new Reflector(owner, &s_weaponModel);
}

Weapon::Item *Reflector::CreateItem() {
    return new Weapon::Item(&s_itemModel);
}

} // namespace

GadgetTypeInfo g_reflectorGadgetTypeInfo = {
    Reflector::s_name, Reflector::Initialize, Reflector::Finalize, 0, 0, 0x80, 0x00F3, 4, 0, 0, 0,
};

/* The weapon kind description (layout in WeaponItem.h). */
UnkWeaponDescription_8005B9D4 g_reflectorDescription = {
    Reflector::s_name,
    Reflector::Create,
    Reflector::CreateItem,
    0,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    20,
    3,
    0x2003,
    0.5f,
    0.4f,
    0.0f,
};
