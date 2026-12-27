/* The weapon kind descriptions "GunBattery" and "BKBattery" and their callbacks (the description
 * layout is in WeaponItem.h). File name inferred from the alphabetical link order of the North
 * American Xbox release (see Game/Weapon.cpp), where the file stands between WeaponBase.cpp and
 * WeaponBazooka.cpp (0x2639A0). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/MetersToUnits.h"
#include "Game/WeaponItem.h"
#include "Game/CharInfo.h"
#include "Game/AudioManager.h"
#include "Game/WeaponEffect.h"
#include "boost/weak_ptr.hpp"

/* The description callbacks: each plays a sound and creates an effect at the matrix it is passed
 * (names and behaviour inferred; confirmed free functions in the North American Xbox release at
 * 0x2639A0 and 0x263A40). */
void PlayGunBatteryShotEffectsAt(const Matrix34 *matrix) {
    AudioManager::Instance()->Play(0x200B, 0, 0);
    fn_8005E418(matrix, 0x18C, boost::weak_ptr<CharInfo>(g_noCharInfo));
}

void PlayBKBatteryShotEffectsAt(const Matrix34 *matrix) {
    AudioManager::Instance()->Play(0x201B, 0, 0);
    fn_8005E418(matrix, 0x192, boost::weak_ptr<CharInfo>(g_noCharInfo));
}

UnkWeaponDescription_8005B9D4 g_gunBatteryDescription = {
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

UnkWeaponDescription_8005B9D4 g_bkBatteryDescription = {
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
