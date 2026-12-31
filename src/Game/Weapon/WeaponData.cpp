/* The gadget types WeaponDataStart and WeaponDataEnd and their hooks, which load and release
 * "common/WeaponResource.one". File name inferred from the two gadgets and from the alphabetical
 * link order of the North American Xbox release (see Weapon.cpp), where the file stands
 * between WeaponDarkHammer.cpp and WeaponEffect.cpp (0x2659F0). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Weapon/Weapon.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Resource/ResourceOneFileReq.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Weapon/WeaponSpecial.h"

/* The weapon types between the two entries add their files to the request list. The first entry
 * clears it and the second registers the archive with that list. The names of the hooks are
 * inferred from the two slots in each entry. */
void InitializeWeaponDataStart();
void FinalizeWeaponDataStart();
void InitializeWeaponDataEnd();
void FinalizeWeaponDataEnd();

GadgetTypeInfo g_weaponDataStartGadgetTypeInfo = {
    "WeaponDataStart",
    InitializeWeaponDataStart,
    FinalizeWeaponDataStart,
    0,
    0,
    0x80,
    0x2584,
    1,
    0,
    0,
    0,
};

GadgetTypeInfo g_weaponDataEndGadgetTypeInfo = {
    "WeaponDataEnd", InitializeWeaponDataEnd, FinalizeWeaponDataEnd, 0, 0, 0x80, 0x2585, 1, 0, 0, 0,
};

void InitializeWeaponDataStart() {
    ClearResourceRequests();
    Weapon::InitializeTable();
    Weapon::InitializeEffects();
    WeaponSpecial::Initialize();
}

void FinalizeWeaponDataStart() {}

void InitializeWeaponDataEnd() {
    ResourceManager::Instance()->Register(
        RESOURCE_WEAPON, new ResourceOneFileReq("common/WeaponResource.one", &g_resourceRequests));
}

void FinalizeWeaponDataEnd() {
    ResourceManager::Instance()->Remove(RESOURCE_WEAPON);
    WeaponSpecial::Finalize();
    Weapon::FinalizeTable();
    Weapon::FinalizeEffects();
}
