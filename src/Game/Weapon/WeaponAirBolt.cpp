/* Weapon::AirBolt::AirBolt (class and namespace names from RTTI, with Weapon::WeaponLockonBase as
 * its direct base). File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Weapon/WeaponAirBolt.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Math/ColorARGB.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace Weapon {
namespace AirBolt {

static const ColorARGB s_lockonColor(0, 0, 0, 0);

AirBolt::AirBolt(const boost::weak_ptr<CharInfo> &owner, Matrix34 *matrices)
    : WeaponLockonBase(owner, 6, Kind::AirBolt), m_muzzleMatrices(matrices) {
    SetDebugColor(s_lockonColor);
}

AirBolt::~AirBolt() {
    if (!m_lockonEffect.expired()) {
        m_lockonEffect.lock()->Deactivate();
    }
}

void AirBolt::Update(float dt) {
    WeaponLockonBase::UpdateLockon(dt);
    SetSearchRay(&m_muzzleMatrices[6], g_airBoltBulletDescription.range);
    TickLockon(dt);
    if (IsLockingOn()) {
        m_effectMatrix = m_muzzleMatrices[6] * Matrix34::RotationY(ToRadians(180.0f));
        if (m_lockonEffect.expired()) {
            m_lockonEffect = LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, &m_effectMatrix,
                                                         COMMON_EFFECT_AIRBOLT_CURSOL, 0);
        }
    } else if (!m_lockonEffect.expired()) {
        m_lockonEffect.lock()->SetStopRequested();
        m_lockonEffect.reset();
    }
}

float AirBolt::OnFire(const boost::shared_ptr<LockonTarget> &target, int shotIndex) {
    Matrix34 *matrix = &m_muzzleMatrices[shotIndex];
    g_airBoltBulletDescription.create(MakeBulletParam(this, matrix, target));
    PlayShotSound(matrix);
    AddFiredCount(1);
    return 0.25f;
}

void AirBolt::OnLockon() {
    AudioManager::Instance()->Play(SE_WV32_BKLOCKON, 0, 0);
}

void AirBolt::PlayShotSound(Matrix34 *matrix) {
    Vector3 pos(GetTranslation(matrix));
    AudioManager::Instance()->Play(SE_WV30_GUNLOFIRE, &pos, 0, SE_OPTION_POSITION, 0, 0);
}

boost::shared_ptr<WeaponLockonBase> AirBolt::Create(const boost::weak_ptr<CharInfo> &owner,
                                                    Matrix34 *matrices) {
    boost::shared_ptr<WeaponLockonBase> weapon(new AirBolt(owner, matrices));
    return weapon;
}

} // namespace AirBolt
} // namespace Weapon
