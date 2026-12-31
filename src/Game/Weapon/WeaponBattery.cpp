/* The descriptions of the weapon kinds GunBattery and BKBattery and the functions that play the
 * effects of their shots. File name inferred from the alphabetical link order of the North American
 * Xbox release (see Weapon.cpp), where the file stands between WeaponBase.cpp and
 * WeaponBazooka.cpp (0x2639A0). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Common/CharInfo.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponEffect.h"
#include "boost/weak_ptr.hpp"

/* Each plays a sound and creates an effect at the matrix (names inferred; free functions in the
 * North American Xbox release, 0x2639A0 and 0x263A40). */
void PlayGunBatteryShotEffectsAt(const Matrix34 *matrix) {
    AudioManager::Instance()->Play(SE_WV11_ANTIAIRCRAFT, 0, 0);
    Weapon::PlayEffect(matrix, COMMON_EFFECT_GUN_BATTERY_FIRE,
                       boost::weak_ptr<CharInfo>(g_noCharInfo));
}

void PlayBKBatteryShotEffectsAt(const Matrix34 *matrix) {
    AudioManager::Instance()->Play(SE_WV27_BIGBARREL, 0, 0);
    Weapon::PlayEffect(matrix, COMMON_EFFECT_BK_BATTERY_FIRE,
                       boost::weak_ptr<CharInfo>(g_noCharInfo));
}

Weapon::Description g_gunBatteryDescription = {
    "GunBattery",
    0,
    0,
    PlayGunBatteryShotEffectsAt,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    0,
    1,
    0,
    0.0f,
    0.2f,
    1.0f,
};

Weapon::Description g_bkBatteryDescription = {
    "BKBattery",
    0,
    0,
    PlayBKBatteryShotEffectsAt,
    MetersToUnits(0.1f),
    MetersToUnits(0.5f),
    0,
    1,
    0,
    0.0f,
    0.2f,
    1.0f,
};
