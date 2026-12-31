/* The VehicleDataStart and VehicleDataEnd set-object types and their hooks. The file name is
 * inferred from the record names, as that of GadgetCommonData.cpp. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Vehicle/VehicleData.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Resource/ResourceOneFileReq.h"
#include "Game/Vehicle/Vehicle.h"

/* The vehicle types between these entries add their files to the request list. The first entry
 * clears it and the last registers the archive with that list. The hook names are inferred from the
 * two slots in each descriptor. */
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
