/* WeaponDataStart and WeaponDataEnd set-object hooks (loading/unloading
 * "common/WeaponResource.one"). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/WeaponItem.h"
#include "Game/fn_8005E418.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFileReq.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80275AC4.h"

GadgetTypeInfo lbl_8051E968 = {
    "WeaponDataStart", fn_8005E300, fn_8005E2FC, 0, 0, 0x80, 0x2584, 1, 0, 0, 0,
};

GadgetTypeInfo lbl_8051E98C = {
    "WeaponDataEnd", fn_8005E2A0, fn_8005E26C, 0, 0, 0x80, 0x2585, 1, 0, 0, 0,
};

void fn_8005E300(void) {
    fn_8006B5A0();
    fn_8005B7FC();
    fn_8005E528();
    fn_80275AF8();
}

void fn_8005E2FC(void) {}

void fn_8005E2A0(void) {
    UnkResourceManager_800122D4::Instance()->Register(
        RESOURCE_WEAPON, new ResourceOneFileReq("common/WeaponResource.one", &lbl_80575EE4));
}

void fn_8005E26C(void) {
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_WEAPON);
    fn_80275AC4();
    fn_8005B77C();
    fn_8005E524();
}
