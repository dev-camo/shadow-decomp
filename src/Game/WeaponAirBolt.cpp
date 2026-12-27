/* Weapon::AirBolt::AirBolt (class and namespace names from RTTI, with Weapon::WeaponLockonBase as
 * its direct base). File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/WeaponAirBolt.h"
#include "Game/AngleConversion.h"
#include "Game/ColorARGB.h"
#include "Game/EffectLauncher.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/AudioManager.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace Weapon {
namespace AirBolt {

static ColorARGB s_lockonColor(0, 0, 0, 0);

AirBolt::AirBolt(const boost::weak_ptr<CharInfo> &owner, Matrix34 *matrices)
    : WeaponLockonBase(owner, 6, Kind::AirBolt), m_muzzleMatrices(matrices) {
    SetDebugColor(s_lockonColor);
}

AirBolt::~AirBolt() {
    if (!m_lockonEffect.expired()) {
        m_lockonEffect.lock()->ClearFlags(1);
    }
}

void AirBolt::Update(float dt) {
    WeaponLockonBase::UpdateLockon(dt);
    SetSearchRay(&m_muzzleMatrices[6], lbl_8051DD8C.field_0x10);
    TickLockon(dt);
    if (IsLockingOn()) {
        m_effectMatrix = m_muzzleMatrices[6] * Matrix34::RotationY(ToRadians(180.0f));
        if (m_lockonEffect.expired()) {
            m_lockonEffect =
                LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, &m_effectMatrix, 0x21B, 0);
        }
    } else if (!m_lockonEffect.expired()) {
        m_lockonEffect.lock()->SetFlags(0x10);
        m_lockonEffect.reset();
    }
}

float AirBolt::OnFire(const boost::shared_ptr<LockonTarget> &target, int frameIndex) {
    Matrix34 *matrix = &m_muzzleMatrices[frameIndex];
    {
        const UnkParams_80051D10 &params = fn_800690E4(this, matrix, target);
        lbl_8051DD8C.create(&params);
    }
    PlayShotSound(matrix);
    AddFiredCount(1);
    return 0.25f;
}

void AirBolt::OnLockon() {
    AudioManager::Instance()->Play(0x2020, 0, 0);
}

void AirBolt::PlayShotSound(Matrix34 *matrix) {
    Vector3 pos(GetTranslation(matrix));
    AudioManager::Instance()->Play(0x201E, &pos, 0, SE_OPTION_POSITION, 0, 0);
}

boost::shared_ptr<WeaponLockonBase> AirBolt::Create(const boost::weak_ptr<CharInfo> &owner,
                                                    Matrix34 *matrices) {
    boost::shared_ptr<WeaponLockonBase> weapon(new AirBolt(owner, matrices));
    return weapon;
}

} // namespace AirBolt
} // namespace Weapon
