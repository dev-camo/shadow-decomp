/* Weapon::ChaosSpear::ChaosSpear (class name from RTTI): the gun that charges and fires a chaos
 * spear. File name inferred from the class. Method names marked "(name inferred)" in the header are
 * not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Weapon/WeaponChaosSpear.h"
#include "Game/Weapon/Bullet/BulletChaosSpear.h"
#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Player/SuperShadowEffectId.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/MinMax.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Math/Geometry.h"

/* The longest charge in seconds (name inferred). */
static const float kMaxCharge = 3.0f;

namespace Weapon {
namespace ChaosSpear {

ChaosSpear::ChaosSpear(const boost::weak_ptr<CharInfo> &owner)
    : WeaponGunBase(owner, Kind::ChaosSpear) {
    m_charge = 0.0f;
    m_chargeSound = false;
    m_charging = false;
    LoadEffectLauncher(EFFECT_LAUNCHER_SUPER_SHADOW);
    m_launcher = GetEffectLauncher(EFFECT_LAUNCHER_SUPER_SHADOW);
}

ChaosSpear::~ChaosSpear() {
    ReleaseEffectLauncher(EFFECT_LAUNCHER_SUPER_SHADOW);
    StopEffect();
    m_sound.Stop();
}

void ChaosSpear::Update(float dt) {
    WeaponGunBase::Update(dt);

    if (m_charging) {
        m_charge = Min(m_charge + dt, kMaxCharge);

        if (!m_chargeSound && m_charge >= 2.4f) {
            m_chargeSound = true;
            AudioManager::Instance()->PlaySerif(0xF, -1, -1);
        }
    }

    UpdateMatrix();
}

float ChaosSpear::GetRange() {
    return Weapon::Bullet::ChaosSpear::GetRange();
}

Vector3 ChaosSpear::GetGripOffset() {
    return Vector3(0.0f, 0.0f, -3.1875f);
}

float ChaosSpear::Shoot(const Vector3 &shooterVelocity) {
    return -1.0f;
}

float ChaosSpear::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    return -1.0f;
}

float ChaosSpear::ShootCharged(const Vector3 &shooterVelocity) {
    Vector3 position;
    Angle3 rotation;

    GetTransform(&position, &rotation);

    Vector3 direction(0.0f, 0.0f, 1.0f);
    direction = RotateZ(direction, rotation.z);
    direction = RotateX(direction, rotation.x);
    direction = RotateY(direction, rotation.y);

    boost::shared_ptr<CharInfo> charInfo(GetOwner().lock());
    Bullet::Side::Id side;
    if (charInfo && charInfo->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        side = Bullet::Side::Player;
    } else {
        side = Bullet::Side::Enemy;
    }

    float charge = m_charge / kMaxCharge;
    Weapon::Bullet::ChaosSpear::Create(
        Bullet::BulletParam(charInfo, side, position, direction, shooterVelocity), charge,
        m_launcher);
    m_sound.Stop();

    /* A full charge has a vibration, a sound and an effect of its own and plays the voice 0x10. The
     * effect of a shorter one grows with the charge. */
    float scale;
    int vibration;
    int sound;
    int effect;
    if (charge >= 1.0f) {
        scale = 1.0f;
        sound = SE_ZH048_CHAOSSPEAR3;
        effect = SUPER_SHADOW_EFFECT_CSSHOOT_MAX;
        vibration = 3;
        AudioManager::Instance()->PlaySerif(0x10, -1, -1);
    } else {
        scale = 1.0f + charge;
        sound = SE_ZH046_CHAOSSPEAR1;
        effect = SUPER_SHADOW_EFFECT_CSSHOOT;
        vibration = 0;
    }

    {
        boost::shared_ptr<CharInfo> owner(GetOwner().lock());
        if (owner) {
            Vibration::Start(vibration, owner->GetUserID());
        }
    }

    AudioManager::Instance()->Play(sound, 0, 0);

    Matrix34 matrix(Matrix34::Translation(position));
    matrix.RotateY(rotation.y);
    matrix.RotateX(rotation.x);
    matrix.RotateZ(rotation.z);
    matrix.Scale(scale, scale, scale);
    m_launcher->LaunchAtMatrix(&matrix, effect, GetTimeScaleSource(charInfo));

    AddFiredCount(1);
    m_charge = 0.0f;
    m_chargeSound = false;
    m_charging = false;
    StopEffect();

    return 0.0f;
}

void ChaosSpear::StartCharge() {
    m_charge = 0.0f;
    m_chargeSound = false;
    m_charging = true;
    m_sound = PlayLoop(SE_ZH047_CHAOSSPEAR2, this);
    StopEffect();
    StartEffect();
}

void ChaosSpear::StopCharge() {
    m_charge = 0.0f;
    m_chargeSound = false;
    m_charging = false;
    m_sound.Stop();
    StopEffect();
}

void ChaosSpear::UpdateMatrix() {
    boost::shared_ptr<CharInfo> charInfo(GetOwner().lock());

    if (charInfo) {
        m_matrix = Matrix34::Translation(charInfo->m_position);

        m_matrix =
            GetRotatedMatrix(m_matrix, &charInfo->m_rotation, fn_801DBD00(charInfo->m_rotateOrder));
    }
}

void ChaosSpear::StartEffect() {
    boost::shared_ptr<CharInfo> charInfo(GetOwner().lock());

    if (charInfo) {
        m_effect = m_launcher->LaunchFollowingMatrix(&m_matrix, SUPER_SHADOW_EFFECT_CSCHARGE,
                                                     GetTimeScaleSource(charInfo));
    }
}

void ChaosSpear::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }
}

} // namespace ChaosSpear
} // namespace Weapon

boost::shared_ptr<Weapon::ChaosSpear::ChaosSpear>
CreateChaosSpear(const boost::weak_ptr<CharInfo> &owner) {
    return boost::shared_ptr<Weapon::ChaosSpear::ChaosSpear>(
        new Weapon::ChaosSpear::ChaosSpear(owner));
}

namespace Weapon {
namespace ChaosSpear {

float ChaosSpear::GetShootBrake() {
    return 0.0f;
}

float ChaosSpear::GetShootReaction() {
    return 1.0f;
}

} // namespace ChaosSpear
} // namespace Weapon
