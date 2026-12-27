/* WeaponDataStart and WeaponDataEnd set-object hooks (loading/unloading
 * "common/WeaponResource.one"). File name inferred from the two gadgets and from the alphabetical
 * link order of the North American Xbox release (see Game/Weapon.cpp), where the file stands
 * between WeaponDarkHammer.cpp and WeaponEffect.cpp (0x2659F0). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Weapon.h"
#include "Game/WeaponEffect.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFileReq.h"
#include "Game/ResourceManager.h"
#include "Game/WeaponSpecial.h"

GadgetTypeInfo lbl_8051E968 = {
    "WeaponDataStart", fn_8005E300, fn_8005E2FC, 0, 0, 0x80, 0x2584, 1, 0, 0, 0,
};

GadgetTypeInfo lbl_8051E98C = {
    "WeaponDataEnd", fn_8005E2A0, fn_8005E26C, 0, 0, 0x80, 0x2585, 1, 0, 0, 0,
};

void fn_8005E300(void) {
    ClearResourceRequests();
    Weapon::InitializeTable();
    fn_8005E528();
    WeaponSpecial::Initialize();
}

void fn_8005E2FC(void) {}

void fn_8005E2A0(void) {
    ResourceManager::Instance()->Register(
        RESOURCE_WEAPON, new ResourceOneFileReq("common/WeaponResource.one", &g_resourceRequests));
}

void fn_8005E26C(void) {
    ResourceManager::Instance()->Remove(RESOURCE_WEAPON);
    WeaponSpecial::Finalize();
    Weapon::FinalizeTable();
    fn_8005E524();
}
