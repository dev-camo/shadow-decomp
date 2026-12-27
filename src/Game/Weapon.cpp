/* The weapon table and the functions that create weapons from it (Game/Weapon.h). File name
 * inferred: the North American Xbox release links the files of the weapons in alphabetical order,
 * and this one comes first there (0x261500). The RTTI strings give the names of ten of these files,
 * such as WeaponLaserRifle.cpp. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */

#include "Game/Bullet.h"
#include "Game/Weapon.h"
#include "Game/WeaponBase.h"
#include "Game/WeaponItem.h"
#include "Game/WeaponUtility.h"
#include "layout_check.h"

namespace Weapon {

/* An entry of the table (names inferred). */
struct TableEntry {
    /* 0x00 */ const Description *description; /* null for a kind that has none */
    /* 0x04 */ bool available;
    /* 0x08 */ int vibrationKind;
    /* 0x0C */ bool canPickUpInVehicle;
};
CHECK_SIZEOF(TableEntry, 0x10);

static TableEntry s_weaponTable[Kind::Count] = {
    {0, false, -1, false},
    {&g_handGunDescription, false, 0, true},
    {&g_subMachineGunDescription, false, 1, true},
    {&g_autoRifleDescription, false, 1, true},
    {&g_antiAircraftRifleDescription, false, 2, true},
    {&g_vulcanDescription, false, 2, true},
    {0, false, -1, true},
    {&g_eggGunDescription, false, 0, true},
    {&g_lightShotDescription, false, 0, true},
    {&g_flashShotDescription, false, 1, true},
    {&g_ringShotDescription, false, 0, true},
    {&g_heavyShotDescription, false, 2, true},
    {&g_grenadeDescription, false, 2, true},
    {&g_bazookaDescription, false, 3, true},
    {&g_tankCannonDescription, false, 3, true},
    {&g_blackBarrelDescription, false, 3, true},
    {&g_bigBarrelDescription, false, 3, true},
    {&g_eggBazookaDescription, false, 3, true},
    {&g_antiTankMissileDescription, false, 2, true},
    {&g_rocketLauncher4Description, false, 2, true},
    {&g_rocketLauncher8Description, false, 2, true},
    {&g_wormShooterDescription, false, 2, true},
    {&g_wideWormShooterDescription, false, 2, true},
    {&g_bigWormShooterDescription, false, 2, true},
    {&g_vacuumPodDescription, false, 0, true},
    {&g_laserRifleDescription, false, 0, true},
    {&g_splitterDescription, false, 0, true},
    {&g_reflectorDescription, false, 0, true},
    {&g_gunBatteryDescription, false, -1, false},
    {&g_bkBatteryDescription, false, -1, false},
    {&g_SurvivalKnifeDescription, false, -1, false},
    {&g_blackSwordDescription, false, -1, false},
    {&g_darkHammerDescription, false, -1, false},
    {&g_EggSpearDescription, false, -1, false},
    {&g_Stick0100Description, false, -1, false},
    {&g_Stick0200Description, false, -1, false},
    {&g_Stick0201Description, false, -1, false},
    {&g_Stick0202Description, false, -1, false},
    {&g_Torch0300Description, false, -1, false},
    {&g_Stick0301Description, false, -1, false},
    {&g_Stick0302Description, false, -1, false},
    {&g_Stick0400Description, false, -1, false},
    {&g_Stick0401Description, false, -1, false},
    {&g_Stick0402Description, false, -1, false},
    {&g_Stick0403Description, false, -1, false},
    {&g_Stick0404Description, false, -1, false},
    {0, false, -1, false},
    {&g_Stick0501Description, false, -1, false},
    {&g_Stick0502Description, false, -1, false},
    {&g_Stick0503Description, false, -1, false},
    {&g_Stick0504Description, false, -1, false},
    {&g_Stick0600Description, false, -1, false},
    {&g_Stick0601Description, false, -1, false},
    {&g_Stick0602Description, false, -1, false},
    {&g_Stick0603Description, false, -1, false},
    {&g_Stick0604Description, false, -1, false},
    {&g_Stick0700Description, false, -1, false},
    {&g_katana01Description, false, -1, false},
    {&g_katana02Description, false, -1, false},
    {&g_satelliteLaser01Description, false, -1, true},
    {&g_satelliteLaser02Description, false, -1, true},
    {&g_vacuumEgg01Description, false, -1, true},
    {&g_vacuumEgg02Description, false, -1, true},
    {&g_omochaoGun01Description, false, 0, true},
    {&g_omochaoGun02Description, false, 0, true},
    {&g_healCannon01Description, false, 3, true},
    {&g_healCannon02Description, false, 3, true},
    {&g_shadowRifleDescription, false, 2, true},
    {0, true, -1, false},
    {0, true, -1, false},
    {0, true, -1, false},
    {0, true, -1, false},
};

/* The kinds that are available from the start. They have no description: the vehicle AirBolt, four
 * characters of the two-player mode and Super Shadow create these weapons themselves. */
static Kind::Id s_builtInKinds[4] = {
    Kind::AirBolt,
    Kind::EmbeddedGun,
    Kind::EmbeddedBazooka,
    Kind::ChaosSpear,
};

bool IsAvailable(Kind::Id kind) {
    return s_weaponTable[kind].available;
}

const char *GetName(Kind::Id kind) {
    const Description *description = s_weaponTable[kind].description;
    if (description != 0) {
        return description->name;
    }
    return "";
}

boost::shared_ptr<WeaponBase> CreateWeapon(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind) {
    if (!s_weaponTable[kind].available) {
        return boost::shared_ptr<WeaponBase>();
    }
    const Description *description = s_weaponTable[kind].description;
    if (description != 0 && description->createWeapon != 0) {
        boost::shared_ptr<WeaponBase> weapon(description->createWeapon(owner));
        weapon->m_self = weapon;
        return weapon;
    }
    return boost::shared_ptr<WeaponBase>();
}

/* The original has this function of the item here (USA (GUPE8P) 0x8005BBEC) and the others in
 * WeaponItem.cpp. */
void Item::SetAmmo(int ammo) {
    m_ammo = ammo;
}

boost::shared_ptr<Item> CreateItem(Kind::Id kind, int ammo) {
    if (s_weaponTable[kind].available) {
        const Description *description = s_weaponTable[kind].description;
        if (description != 0 && description->createItem != 0) {
            Item *item = description->createItem();
            item->m_kind = kind;
            item->SetAmmo(ammo);
            return boost::shared_ptr<Item>(item);
        }
    }
    return boost::shared_ptr<Item>();
}

int GetDefaultAmmo(Kind::Id kind) {
    const Description *description = s_weaponTable[kind].description;
    if (description != 0) {
        return description->ammo;
    }
    return 0;
}

int GetHandPair(Kind::Id kind) {
    const Description *description = s_weaponTable[kind].description;
    if (description != 0) {
        return description->handPair;
    }
    return 0;
}

unsigned short GetPickupSound(Kind::Id kind) {
    const Description *description = s_weaponTable[kind].description;
    if (description != 0) {
        return static_cast<unsigned short>(description->pickupSound);
    }
    return 0xFFFF;
}

float GetGripAngleRatio(Kind::Id kind) {
    const Description *description = s_weaponTable[kind].description;
    if (description != 0) {
        return description->gripAngleRatio;
    }
    return 0.0f;
}

float GetShootReaction(Kind::Id kind) {
    const Description *description = s_weaponTable[kind].description;
    if (description != 0) {
        return description->shootReaction;
    }
    return 0.0f;
}

float GetShootBrake(Kind::Id kind) {
    const Description *description = s_weaponTable[kind].description;
    if (description != 0) {
        return description->shootBrake;
    }
    return 0.0f;
}

Vector2 GetCollisionSize(Kind::Id kind) {
    const Description *description = s_weaponTable[kind].description;
    if (description != 0) {
        return Vector2(description->collisionRadius, description->collisionHalfLength);
    }
    return g_zeroVector2;
}

void PlayShootEffect(Kind::Id kind, const Matrix34 &matrix) {
    const Description *description = s_weaponTable[kind].description;
    if (description != 0 && description->shootEffect != 0) {
        description->shootEffect(&matrix);
    }
}

int GetVibrationKind(Kind::Id kind) {
    return s_weaponTable[kind].vibrationKind;
}

bool CanPickUpInVehicle(Kind::Id kind) {
    return s_weaponTable[kind].canPickUpInVehicle;
}

void InitializeTable() {
    GetVariableGroup();
}

void FinalizeTable() {
    DeleteVariableGroup();
    for (u32 i = 0; i < sizeof(s_weaponTable) / sizeof(s_weaponTable[0]); i++) {
        s_weaponTable[i].available = false;
    }
    /* The loop above has cleared these four already; the original clears them again. */
    for (u32 i = 0; i < sizeof(s_builtInKinds) / sizeof(s_builtInKinds[0]); i++) {
        s_weaponTable[s_builtInKinds[i]].available = false;
    }
}

void SetAvailable(Kind::Id kind) {
    s_weaponTable[kind].available = true;
}

} // namespace Weapon
