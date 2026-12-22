/* WeaponDataStart and WeaponDataEnd set-object hooks (loading/unloading
 * "common/WeaponResource.one") and weapon effect launcher helpers. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/WeaponItem.h"
#include "Game/fn_8005E418.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFileReq.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80275AC4.h"

GadgetTypeInfo lbl_8051E968 = {
    "WeaponDataStart", fn_8005E300, fn_8005E2FC, 0, 0, 0x80, 0x2584, 1, 0, 0, 0,
};

GadgetTypeInfo lbl_8051E98C = {
    "WeaponDataEnd", fn_8005E2A0, fn_8005E26C, 0, 0, 0x80, 0x2585, 1, 0, 0, 0,
};

void fn_8005E528(void) {}

void fn_8005E524(void) {}

const float *fn_8005E4B8(const boost::weak_ptr<CharInfo> &owner) {
    const float *result;
    if (!owner.expired()) {
        result = owner.lock()->field_0x60 + 1;
    } else {
        result = &lbl_8057D6A0.field_0xC.field_0x10;
    }
    return result;
}

boost::weak_ptr<Effect::System::EffectElement> fn_8005E468(const Fn8040Matrix34 *matrix, int id,
                                                           const boost::weak_ptr<CharInfo> &owner) {
    return fn_801D2C28(0, matrix, id, fn_8005E4B8(owner));
}

boost::weak_ptr<Effect::System::EffectElement> fn_8005E418(const Fn8040Matrix34 *matrix, int id,
                                                           const boost::weak_ptr<CharInfo> &owner) {
    return fn_801D2B74(0, matrix, id, fn_8005E4B8(owner));
}

boost::weak_ptr<Effect::System::EffectElement> fn_8005E3D0(int id,
                                                           const boost::weak_ptr<CharInfo> &owner) {
    return fn_801D2BB0(0, id, fn_8005E4B8(owner));
}

boost::weak_ptr<Effect::System::EffectElement> fn_8005E374(int arg0, const Fn8040Vector3 *position,
                                                           const Fn8040Vector3 *direction, int id,
                                                           const boost::weak_ptr<CharInfo> &owner) {
    /* position must be non-null (unchecked, inferred precondition): fn_801D2AFC takes it by
     * reference. */
    return fn_801D2AFC(arg0, *position, direction, id, fn_8005E4B8(owner));
}

boost::weak_ptr<Effect::System::EffectElement> fn_8005E32C(const Fn8040Vector3 &position,
                                                           const Fn8040Vector3 &direction, int id,
                                                           const boost::weak_ptr<CharInfo> &owner) {
    return fn_8005E374(0, &position, &direction, id, owner);
}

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
