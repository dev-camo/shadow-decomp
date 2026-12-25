/* WeaponDataStart and WeaponDataEnd set-object hooks (loading/unloading
 * "common/WeaponResource.one"). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/WeaponItem.h"
#include "Game/fn_8005E418.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFileReq.h"
#include "Game/ResourceManager.h"
#include "Game/fn_80275AC4.h"

GadgetTypeInfo lbl_8051E968 = {
    "WeaponDataStart", fn_8005E300, fn_8005E2FC, 0, 0, 0x80, 0x2584, 1, 0, 0, 0,
};

GadgetTypeInfo lbl_8051E98C = {
    "WeaponDataEnd", fn_8005E2A0, fn_8005E26C, 0, 0, 0x80, 0x2585, 1, 0, 0, 0,
};

void fn_8005E300(void) {
    ClearResourceRequests();
    fn_8005B7FC();
    fn_8005E528();
    fn_80275AF8();
}

void fn_8005E2FC(void) {}

void fn_8005E2A0(void) {
    ResourceManager::Instance()->Register(
        RESOURCE_WEAPON, new ResourceOneFileReq("common/WeaponResource.one", &g_resourceRequests));
}

void fn_8005E26C(void) {
    ResourceManager::Instance()->Remove(RESOURCE_WEAPON);
    fn_80275AC4();
    fn_8005B77C();
    fn_8005E524();
}
