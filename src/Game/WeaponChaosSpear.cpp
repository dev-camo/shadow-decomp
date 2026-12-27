/* Weapon::ChaosSpear::ChaosSpear (class name from RTTI): the gun that charges and fires a chaos
 * spear. File name inferred from the class. Method names marked "(name inferred)" in the header are
 * not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/WeaponChaosSpear.h"
#include "Game/BulletChaosSpear.h"
#include "Game/CharInfo.h"
#include "Game/EffectLauncher.h"
#include "Game/fn_80169BB0.h"
#include "Game/MinMax.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/AudioManager.h"
#include "Game/WeaponEffect.h"
#include "Game/fn_8040_vector_types.h"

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

float ChaosSpear::fn_8005CF14() {
    return Weapon::Bullet::ChaosSpear::GetRange();
}

Vector3 ChaosSpear::fn_8005CEF8() {
    return Vector3(0.0f, 0.0f, -3.1875f);
}

float ChaosSpear::Shoot(const Vector3 &arg) {
    return -1.0f;
}

float ChaosSpear::ShootAt(const Vector3 &arg, const Vector3 &target) {
    return -1.0f;
}

float ChaosSpear::fn_8005C0CC(const Vector3 &arg) {
    Vector3 position;
    UnkRotation3 rotation;

    fn_8005CF90(&position, &rotation);

    Vector3 direction(0.0f, 0.0f, 1.0f);
    direction = RotateZ(direction, rotation.z);
    direction = RotateX(direction, rotation.x);
    direction = RotateY(direction, rotation.y);

    boost::shared_ptr<CharInfo> charInfo(GetOwner().lock());
    /* The block's arg2: 0 when the owner locks and is of CATEGORY_PLAYER, else 1 (as in
     * fn_80069424). */
    int arg2;
    if (charInfo.get() != 0 && charInfo->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        arg2 = 0;
    } else {
        arg2 = 1;
    }

    float charge = m_charge / kMaxCharge;
    Weapon::Bullet::ChaosSpear::Create(UnkParams_80051D10(charInfo, arg2, position, direction, arg),
                                       m_launcher, charge);
    m_sound.Stop();

    /* A full charge passes 0x10 to AudioManager::PlaySerif, requests sound 0x8130, passes 3 to
     * fn_8034DF48 and requests effect 0xF at the scale 1; a shorter one requests sound 0x812E,
     * passes 0 and requests effect 0 at the scale 1 + charge. fn_8034DF48 is called only when the
     * owner locks again; AudioManager::Play plays the sound only when it obtains a sound object,
     * and Launcher::LaunchAtMatrix applies the matrix only when the effect locks. */
    float scale;
    int object;
    int sound;
    int effect;
    if (charge >= 1.0f) {
        scale = 1.0f;
        sound = 0x8130;
        effect = 0xF;
        object = 3;
        AudioManager::Instance()->PlaySerif(0x10, -1, -1);
    } else {
        scale = 1.0f + charge;
        sound = 0x812E;
        effect = 0;
        object = 0;
    }

    {
        boost::shared_ptr<CharInfo> owner(GetOwner().lock());
        if (owner.get() != 0) {
            fn_8034DF48(object, owner->GetUserID());
        }
    }

    AudioManager::Instance()->Play(sound, 0, 0);

    Matrix34 matrix(Matrix34::Translation(position));
    matrix.RotateY(rotation.y);
    matrix.RotateX(rotation.x);
    matrix.RotateZ(rotation.z);
    matrix.Scale(scale, scale, scale);
    m_launcher->LaunchAtMatrix(&matrix, effect, GetTimeScaleSource(charInfo));

    fn_8005EB94(1);
    m_charge = 0.0f;
    m_chargeSound = false;
    m_charging = false;
    StopEffect();

    return 0.0f;
}

void ChaosSpear::fn_8005C0D4() {
    m_charge = 0.0f;
    m_chargeSound = false;
    m_charging = true;
    m_sound = PlayLoop(0x812F, this);
    StopEffect();
    StartEffect();
}

void ChaosSpear::fn_8005C0D8() {
    m_charge = 0.0f;
    m_chargeSound = false;
    m_charging = false;
    m_sound.Stop();
    StopEffect();
}

void ChaosSpear::UpdateMatrix() {
    boost::shared_ptr<CharInfo> charInfo(GetOwner().lock());

    if (charInfo.get() != 0) {
        m_matrix = Matrix34::Translation(charInfo->m_position);

        m_matrix =
            GetRotatedMatrix(m_matrix, &charInfo->m_rotation, fn_801DBD00(charInfo->m_rotateOrder));
    }
}

void ChaosSpear::StartEffect() {
    boost::shared_ptr<CharInfo> charInfo(GetOwner().lock());

    if (charInfo.get() != 0) {
        m_effect = m_launcher->LaunchFollowingMatrix(&m_matrix, 9, GetTimeScaleSource(charInfo));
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
