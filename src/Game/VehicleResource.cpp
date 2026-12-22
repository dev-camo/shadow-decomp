/* The VehicleDataStart and VehicleDataEnd set-object types, their hooks and the vehicle helpers
 * that follow them. The file name is inferred from the record names and the resource
 * "common/vehicleResource.one". Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/VehicleResource.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliBase.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/ResourceOneFileReq.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/VehicleTask.h"
#include "Game/WeaponItem.h"

using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultList;

GadgetTypeInfo lbl_8053BF10 = {
    "VehicleDataStart", fn_801C0658, fn_801C0654, 0, 0, 0x80, 0x258C, 1, 0, 0, 0,
};
GadgetTypeInfo lbl_8053BF34 = {
    "VehicleDataEnd", fn_801C05F8, fn_801C05CC, 0, 0, 0x80, 0x258D, 1, 0, 0, 0,
};

void fn_801C0ADC(void) {}

int fn_801C0AD4(void) {
    return 0;
}

boost::shared_ptr<CharaColliAttack>
fn_801C08F0(boost::weak_ptr<CharInfo> owner, AttackCallback callback0, AttackCallback callback1) {
    boost::shared_ptr<CharaColliAttack> attack =
        boost::shared_ptr<CharaColliAttack>(new CharaColliAttack());

    if (attack.get() != 0) {
        attack->fn_80054DD0(3, 0.0f, 0x21, callback0, callback1);
        attack->m_owner = owner;
    }

    return attack;
}

void fn_801C067C(Vehicle::TVehicleBase *vehicle, boost::shared_ptr<CharaColliBase> probe) {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();

    if (vehicle->fn_801B67C4().expired()) {
        return;
    }
    if (probe.get() == 0) {
        return;
    }

    CollisionResultList *hits = probe->GetHits();

    /* The original tests the list's address as well (0x801C06C0 in USA (GUPE8P)), although it
     * cannot be null for a non-null probe. */
    if (hits == 0) {
        return;
    }
    if (!fn_800B7694(vehicle->fn_801B67C4().lock())) {
        return;
    }

    for (UnkProbeIterator_80027374 iterator(hits->fn_8001EE04()); iterator != hits->fn_8001EDEC();
         fn_80027374(&iterator, 0)) {
        boost::weak_ptr<CharaColliBase> target = fn_800587A0(&iterator.node->target);
        boost::shared_ptr<CharInfo> charInfo = fn_800C4568(world, target).lock();

        if (charInfo.get() != 0) {
            switch (charInfo->GetField0x50()) {
            case 0x34:
                if (fn_8005B81C(charInfo->field_0x34)) {
                    charInfo->fn_801DC980(
                        new UseCommand(boost::weak_ptr<CharInfo>(vehicle->GetSelf())));
                }
                break;
            }
        }
    }
}

void fn_801C0658(void) {
    fn_8006B5A0();
    fn_801B48B4();
}

void fn_801C0654(void) {}

void fn_801C05F8(void) {
    UnkResourceManager_800122D4::Instance()->Register(
        RESOURCE_VEHICLE, new ResourceOneFileReq("common/vehicleResource.one", &lbl_80575EE4));
}

void fn_801C05CC(void) {
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_VEHICLE);
    fn_801B486C();
}
