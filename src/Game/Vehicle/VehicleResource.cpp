/* The VehicleDataStart and VehicleDataEnd set-object types, their hooks and the vehicle helpers
 * that follow them. The file name is inferred from the record names and the resource
 * "common/vehicleResource.one". Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Vehicle/VehicleResource.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Resource/ResourceOneFileReq.h"
#include "Game/Vehicle/TVehicleBase.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Vehicle/Vehicle.h"
#include "Game/Weapon/Weapon.h"

using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The vehicle types between these entries add their files to the request list.
 * The first entry clears it and the last registers the archive with that list.
 * The hook names are inferred from the two slots in each descriptor. */
void InitializeVehicleDataStart();
void FinalizeVehicleDataStart();
void InitializeVehicleDataEnd();
void FinalizeVehicleDataEnd();

GadgetTypeInfo g_vehicleDataStartGadgetTypeInfo = {
    "VehicleDataStart",
    InitializeVehicleDataStart,
    FinalizeVehicleDataStart,
    0,
    0,
    0x80,
    0x258C,
    1,
    0,
    0,
    0,
};
GadgetTypeInfo g_vehicleDataEndGadgetTypeInfo = {
    "VehicleDataEnd",
    InitializeVehicleDataEnd,
    FinalizeVehicleDataEnd,
    0,
    0,
    0x80,
    0x258D,
    1,
    0,
    0,
    0,
};

void fn_801C0ADC(void) {}

int fn_801C0AD4(void) {
    return 0;
}

boost::shared_ptr<CharaColliAttack> CreateVehicleAttack(boost::weak_ptr<CharInfo> owner,
                                                        AttackCallback hitBeforeCallback,
                                                        AttackCallback hitAfterCallback) {
    boost::shared_ptr<CharaColliAttack> attack =
        boost::shared_ptr<CharaColliAttack>(new CharaColliAttack());

    if (attack) {
        attack->SetAttack(ATTACK_LEVEL_3, 0.0f, ATTACK_KIND_BODY | ATTACK_KIND_VEHICLE,
                          hitBeforeCallback, hitAfterCallback);
        attack->m_owner = owner;
    }

    return attack;
}

void PickUpWeapons(Vehicle::TVehicleBase *vehicle, boost::shared_ptr<CharaColliBase> colli) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();

    if (vehicle->GetDriver().expired()) {
        return;
    }
    if (!colli) {
        return;
    }

    CollisionResultList *hits = colli->GetHits();

    /* The original tests the list's address as well (0x801C06C0 in USA (GUPE8P)), although it
     * cannot be null here. */
    if (!hits) {
        return;
    }
    if (!CanPlayerPickUpWeapons(vehicle->GetDriver().lock())) {
        return;
    }

    for (CollisionResultIterator iterator(hits->Begin()); iterator != hits->End(); iterator++) {
        boost::weak_ptr<CharaColliBase> target = (*iterator)->GetTarget();
        boost::shared_ptr<CharInfo> charInfo = manager->GetOwner(target).lock();

        if (charInfo) {
            switch (charInfo->GetId()) {
            case CharInfo::ID_WEAPON:
                if (Weapon::CanPickUpInVehicle(charInfo->m_weaponKind)) {
                    charInfo->ReceiveCommand(
                        new UseCommand(boost::weak_ptr<CharInfo>(vehicle->GetSelf())));
                }
                break;
            }
        }
    }
}

void InitializeVehicleDataStart() {
    ClearResourceRequests();
    Vehicle::InitializeTable();
}

void FinalizeVehicleDataStart() {}

/* If allocation fails, Register receives a null request. */
void InitializeVehicleDataEnd() {
    ResourceManager::Instance()->Register(
        RESOURCE_VEHICLE,
        new ResourceOneFileReq("common/vehicleResource.one", &g_resourceRequests));
}

void FinalizeVehicleDataEnd() {
    ResourceManager::Instance()->Remove(RESOURCE_VEHICLE);
    Vehicle::FinalizeTable();
}
