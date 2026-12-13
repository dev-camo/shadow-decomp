/* Weapon type table and Weapon::Item / Weapon::WeaponBase factories (USA (GUPE8P)
 * 0x8005B760..0x8005C0CC; original file name unknown). Definitions are in reverse address order
 * for MWCC's -inline deferred emission. */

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

extern "C" {
extern const UnkWeaponDescription_8005B9D4 g_handGunDescription;
extern const UnkWeaponDescription_8005B9D4 g_subMachineGunDescription;
extern const UnkWeaponDescription_8005B9D4 g_autoRifleDescription;
extern const UnkWeaponDescription_8005B9D4 g_antiAircraftRifleDescription;
extern const UnkWeaponDescription_8005B9D4 g_vulcanDescription;
extern const UnkWeaponDescription_8005B9D4 lbl_80541E7C;
extern const UnkWeaponDescription_8005B9D4 g_lightShotDescription;
extern const UnkWeaponDescription_8005B9D4 g_flashShotDescription;
extern const UnkWeaponDescription_8005B9D4 g_ringShotDescription;
extern const UnkWeaponDescription_8005B9D4 lbl_80559E84;
extern const UnkWeaponDescription_8005B9D4 g_grenadeDescription;
extern const UnkWeaponDescription_8005B9D4 g_bazookaDescription;
extern const UnkWeaponDescription_8005B9D4 g_tankCannonDescription;
extern const UnkWeaponDescription_8005B9D4 g_blackBarrelDescription;
extern const UnkWeaponDescription_8005B9D4 g_bigBarrelDescription;
extern const UnkWeaponDescription_8005B9D4 lbl_80541DCC;
extern const UnkWeaponDescription_8005B9D4 g_antiTankMissileDescription;
extern const UnkWeaponDescription_8005B9D4 g_rocketLauncher4Description;
extern const UnkWeaponDescription_8005B9D4 g_rocketLauncher8Description;
extern const UnkWeaponDescription_8005B9D4 lbl_8054D0B8;
extern const UnkWeaponDescription_8005B9D4 lbl_8054D10C;
extern const UnkWeaponDescription_8005B9D4 lbl_8054D160;
extern const UnkWeaponDescription_8005B9D4 g_vacuumPodDescription;
extern const UnkWeaponDescription_8005B9D4 g_laserRifleDescription;
extern const UnkWeaponDescription_8005B9D4 g_splitterDescription;
extern const UnkWeaponDescription_8005B9D4 g_reflectorDescription;
extern const UnkWeaponDescription_8005B9D4 lbl_80542080;
extern const UnkWeaponDescription_8005B9D4 lbl_805420B0;
extern const UnkWeaponDescription_8005B9D4 g_SurvivalKnifeDescription;
extern const UnkWeaponDescription_8005B9D4 g_blackSwordDescription;
extern const UnkWeaponDescription_8005B9D4 lbl_80559DD4;
extern const UnkWeaponDescription_8005B9D4 g_EggSpearDescription;
extern const UnkWeaponDescription_8005B9D4 g_Stick0100Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0200Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0201Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0202Description;
extern const UnkWeaponDescription_8005B9D4 lbl_80547D3C;
extern const UnkWeaponDescription_8005B9D4 g_Stick0301Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0302Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0400Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0401Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0402Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0403Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0404Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0501Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0502Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0503Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0504Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0600Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0601Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0602Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0603Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0604Description;
extern const UnkWeaponDescription_8005B9D4 g_Stick0700Description;
extern const UnkWeaponDescription_8005B9D4 lbl_8054D2C0;
extern const UnkWeaponDescription_8005B9D4 lbl_8054D2F0;
extern const UnkWeaponDescription_8005B9D4 lbl_8054D460;
extern const UnkWeaponDescription_8005B9D4 lbl_8054D490;
extern const UnkWeaponDescription_8005B9D4 UnkVacuumEgg01Desc_8054D5B0;
extern const UnkWeaponDescription_8005B9D4 UnkVacuumEgg02Desc_8054D5E0;
extern const UnkWeaponDescription_8005B9D4 lbl_8054D380;
extern const UnkWeaponDescription_8005B9D4 lbl_8054D3B0;
extern const UnkWeaponDescription_8005B9D4 lbl_8054D200;
extern const UnkWeaponDescription_8005B9D4 lbl_8054D230;
extern const UnkWeaponDescription_8005B9D4 lbl_8054D518;
}

UnkWeaponTableEntry_8051DF38 lbl_8051DF38[0x48] = {
    {0, false, -1, false},
    {&g_handGunDescription, false, 0, true},
    {&g_subMachineGunDescription, false, 1, true},
    {&g_autoRifleDescription, false, 1, true},
    {&g_antiAircraftRifleDescription, false, 2, true},
    {&g_vulcanDescription, false, 2, true},
    {0, false, -1, true},
    {&lbl_80541E7C, false, 0, true},
    {&g_lightShotDescription, false, 0, true},
    {&g_flashShotDescription, false, 1, true},
    {&g_ringShotDescription, false, 0, true},
    {&lbl_80559E84, false, 2, true},
    {&g_grenadeDescription, false, 2, true},
    {&g_bazookaDescription, false, 3, true},
    {&g_tankCannonDescription, false, 3, true},
    {&g_blackBarrelDescription, false, 3, true},
    {&g_bigBarrelDescription, false, 3, true},
    {&lbl_80541DCC, false, 3, true},
    {&g_antiTankMissileDescription, false, 2, true},
    {&g_rocketLauncher4Description, false, 2, true},
    {&g_rocketLauncher8Description, false, 2, true},
    {&lbl_8054D0B8, false, 2, true},
    {&lbl_8054D10C, false, 2, true},
    {&lbl_8054D160, false, 2, true},
    {&g_vacuumPodDescription, false, 0, true},
    {&g_laserRifleDescription, false, 0, true},
    {&g_splitterDescription, false, 0, true},
    {&g_reflectorDescription, false, 0, true},
    {&lbl_80542080, false, -1, false},
    {&lbl_805420B0, false, -1, false},
    {&g_SurvivalKnifeDescription, false, -1, false},
    {&g_blackSwordDescription, false, -1, false},
    {&lbl_80559DD4, false, -1, false},
    {&g_EggSpearDescription, false, -1, false},
    {&g_Stick0100Description, false, -1, false},
    {&g_Stick0200Description, false, -1, false},
    {&g_Stick0201Description, false, -1, false},
    {&g_Stick0202Description, false, -1, false},
    {&lbl_80547D3C, false, -1, false},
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
    {&lbl_8054D2C0, false, -1, false},
    {&lbl_8054D2F0, false, -1, false},
    {&lbl_8054D460, false, -1, true},
    {&lbl_8054D490, false, -1, true},
    {&UnkVacuumEgg01Desc_8054D5B0, false, -1, true},
    {&UnkVacuumEgg02Desc_8054D5E0, false, -1, true},
    {&lbl_8054D380, false, 0, true},
    {&lbl_8054D3B0, false, 0, true},
    {&lbl_8054D200, false, 3, true},
    {&lbl_8054D230, false, 3, true},
    {&lbl_8054D518, false, 2, true},
    {0, true, -1, false},
    {0, true, -1, false},
    {0, true, -1, false},
    {0, true, -1, false},
};

int lbl_8051E3B8[4] = {0x44, 0x45, 0x46, 0x47};

extern "C" bool fn_8005BF14(int type) {
    return lbl_8051DF38[type].available;
}

extern "C" const char *fn_8005BEEC(int type) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[type].desc;
    if (desc != 0) {
        return desc->name;
    }
    return "";
}

extern "C" boost::shared_ptr<Weapon::WeaponBase> fn_8005BBF4(const boost::weak_ptr<CharInfo> &owner,
                                                             int type) {
    if (!lbl_8051DF38[type].available) {
        return boost::shared_ptr<Weapon::WeaponBase>();
    }
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[type].desc;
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

extern "C" boost::shared_ptr<Weapon::Item> fn_8005B9D4(int type, int arg1) {
    if (lbl_8051DF38[type].available) {
        const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[type].desc;
        if (desc != 0 && desc->createItem != 0) {
            Weapon::Item *item = desc->createItem();
            item->m_type = type;
            item->fn_8005BBEC(arg1);
            return boost::shared_ptr<Weapon::Item>(item);
        }
    }
    return boost::shared_ptr<Weapon::Item>();
}

extern "C" int fn_8005B9AC(int type) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[type].desc;
    if (desc != 0) {
        return desc->field_0x18;
    }
    return 0;
}

extern "C" int fn_8005B984(int type) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[type].desc;
    if (desc != 0) {
        return desc->field_0x1C;
    }
    return 0;
}

extern "C" unsigned short fn_8005B954(int type) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[type].desc;
    if (desc != 0) {
        return static_cast<unsigned short>(desc->field_0x20);
    }
    return 0xFFFF;
}

extern "C" float fn_8005B92C(int type) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[type].desc;
    if (desc != 0) {
        return desc->field_0x24;
    }
    return 0.0f;
}

extern "C" float fn_8005B904(int type) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[type].desc;
    if (desc != 0) {
        return desc->field_0x28;
    }
    return 0.0f;
}

extern "C" float fn_8005B8DC(int type) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[type].desc;
    if (desc != 0) {
        return desc->field_0x2C;
    }
    return 0.0f;
}

extern "C" Fn8040Vector2 fn_8005B898(int type) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[type].desc;
    if (desc != 0) {
        return Fn8040Vector2(desc->field_0x10, desc->field_0x14);
    }
    return lbl_805F1358;
}

extern "C" void fn_8005B84C(int type, const Fn8040Matrix34 &matrix) {
    const UnkWeaponDescription_8005B9D4 *desc = lbl_8051DF38[type].desc;
    if (desc != 0 && desc->field_0xC != 0) {
        desc->field_0xC(&matrix);
    }
}

extern "C" int fn_8005B834(int type) {
    return lbl_8051DF38[type].field_0x8;
}

extern "C" bool fn_8005B81C(int type) {
    return lbl_8051DF38[type].field_0xC;
}

extern "C" int fn_8005B7FC(void) {
    return fn_800690D8();
}

extern "C" void fn_8005B77C(void) {
    fn_800690E0();
    for (int i = 0; i < 0x48; ++i) {
        lbl_8051DF38[i].available = false;
    }
    for (int i = 0; i < 4; ++i) {
        lbl_8051DF38[lbl_8051E3B8[i]].available = false;
    }
}

extern "C" void fn_8005B760(int type) {
    lbl_8051DF38[type].available = true;
}
