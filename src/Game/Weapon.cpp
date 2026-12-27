/* Weapon table and Weapon::Item / Weapon::WeaponBase factories (USA (GUPE8P)
 * 0x8005B760..0x8005C0CC). File name inferred: the North American Xbox release links the files of
 * the weapons in alphabetical order, and this one comes first there (0x261500). The RTTI strings
 * give the names of ten of these files, such as WeaponLaserRifle.cpp. Definitions are in reverse
 * address order for MWCC's -inline deferred emission. */

#include "Game/UnkParams_80051D10.h"
#include "Game/WeaponBase.h"
#include "Game/WeaponItem.h"
#include "layout_check.h"

struct UnkWeaponTableEntry_8051DF38 {
    /* 0x00 */ const UnkWeaponDescription_8005B9D4 *desc;
    /* 0x04 */ bool available;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ bool field_0xC;
};
CHECK_SIZEOF(UnkWeaponTableEntry_8051DF38, 0x10);

UnkWeaponTableEntry_8051DF38 lbl_8051DF38[Weapon::Kind::Count] = {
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

Weapon::Kind::Id lbl_8051E3B8[4] = {Weapon::Kind::AirBolt, Weapon::Kind::EmbeddedGun,
                                    Weapon::Kind::EmbeddedBazooka, Weapon::Kind::ChaosSpear};

extern "C" bool fn_8005BF14(Weapon::Kind::Id kind) {
    return lbl_8051DF38[kind].available;
}

extern "C" const char *fn_8005BEEC(Weapon::Kind::Id kind) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[kind].desc;
    if (desc != 0) {
        return desc->name;
    }
    return "";
}

extern "C" boost::shared_ptr<Weapon::WeaponBase> fn_8005BBF4(const boost::weak_ptr<CharInfo> &owner,
                                                             Weapon::Kind::Id kind) {
    if (!lbl_8051DF38[kind].available) {
        return boost::shared_ptr<Weapon::WeaponBase>();
    }
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[kind].desc;
    if (desc != 0 && desc->field_0x4 != 0) {
        boost::shared_ptr<Weapon::WeaponBase> weapon(desc->field_0x4(owner));
        weapon->field_0x4 = weapon;
        return weapon;
    }
    return boost::shared_ptr<Weapon::WeaponBase>();
}

void Weapon::Item::fn_8005BBEC(int value) {
    field_0xC = value;
}

extern "C" boost::shared_ptr<Weapon::Item> fn_8005B9D4(Weapon::Kind::Id kind, int arg1) {
    if (lbl_8051DF38[kind].available) {
        const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[kind].desc;
        if (desc != 0 && desc->createItem != 0) {
            Weapon::Item *item = desc->createItem();
            item->m_kind = kind;
            item->fn_8005BBEC(arg1);
            return boost::shared_ptr<Weapon::Item>(item);
        }
    }
    return boost::shared_ptr<Weapon::Item>();
}

extern "C" int fn_8005B9AC(Weapon::Kind::Id kind) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[kind].desc;
    if (desc != 0) {
        return desc->field_0x18;
    }
    return 0;
}

extern "C" int fn_8005B984(Weapon::Kind::Id kind) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[kind].desc;
    if (desc != 0) {
        return desc->field_0x1C;
    }
    return 0;
}

extern "C" unsigned short fn_8005B954(Weapon::Kind::Id kind) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[kind].desc;
    if (desc != 0) {
        return static_cast<unsigned short>(desc->field_0x20);
    }
    return 0xFFFF;
}

extern "C" float fn_8005B92C(Weapon::Kind::Id kind) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[kind].desc;
    if (desc != 0) {
        return desc->field_0x24;
    }
    return 0.0f;
}

extern "C" float fn_8005B904(Weapon::Kind::Id kind) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[kind].desc;
    if (desc != 0) {
        return desc->shootReaction;
    }
    return 0.0f;
}

extern "C" float fn_8005B8DC(Weapon::Kind::Id kind) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[kind].desc;
    if (desc != 0) {
        return desc->field_0x2C;
    }
    return 0.0f;
}

extern "C" Vector2 fn_8005B898(Weapon::Kind::Id kind) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[kind].desc;
    if (desc != 0) {
        return Vector2(desc->field_0x10, desc->field_0x14);
    }
    return g_zeroVector2;
}

extern "C" void fn_8005B84C(Weapon::Kind::Id kind, const Matrix34 &matrix) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[kind].desc;
    if (desc != 0 && desc->shootEffect != 0) {
        desc->shootEffect(&matrix);
    }
}

extern "C" int fn_8005B834(Weapon::Kind::Id kind) {
    return lbl_8051DF38[kind].field_0x8;
}

extern "C" bool fn_8005B81C(Weapon::Kind::Id kind) {
    return lbl_8051DF38[kind].field_0xC;
}

extern "C" int fn_8005B7FC(void) {
    return fn_800690D8();
}

extern "C" void fn_8005B77C(void) {
    fn_800690E0();
    for (int i = 0; i < static_cast<int>(sizeof(lbl_8051DF38) / sizeof(lbl_8051DF38[0])); ++i) {
        lbl_8051DF38[i].available = false;
    }
    /* The original clears the four kinds in lbl_8051E3B8 again even though the loop above already
     * cleared every entry in lbl_8051DF38. */
    for (int i = 0; i < static_cast<int>(sizeof(lbl_8051E3B8) / sizeof(lbl_8051E3B8[0])); ++i) {
        lbl_8051DF38[lbl_8051E3B8[i]].available = false;
    }
}

extern "C" void fn_8005B760(Weapon::Kind::Id kind) {
    lbl_8051DF38[kind].available = true;
}
