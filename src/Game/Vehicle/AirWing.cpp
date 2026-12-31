/* Vehicle::BirdBase::AirWing (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/Vehicle/AirWing.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Vehicle/VehicleEffect.h"
#include "Game/Vehicle/Vehicle.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Vehicle/VehicleFile.h"

const char *Vehicle::BirdBase::AirWing::s_name = "AirWing";

/* AirWing parameters for the BirdBase constructor (name inferred). */
static Vehicle::BirdBase::BirdBaseParams s_params = {
    MetersToUnits(1.5f),
    MetersToUnits(1.4f),
    5.0f,
    500.0f,
    1900.0f,
    0.125f,
    2.0f,
    150.0f,
    1.0f,
    2.0f,
    30.0f,
    60.0f,
    1.0f,
    10.0f,
    130.0f,
    1.0f,
    100.0f,
    2.0f,
    200.0f,
    3.0f,
    2.0f,
    2.0f,
    1.0f,
};

namespace Vehicle {
namespace BirdBase {

inline AirWing::AirWing(Kind::Id kind) : BirdBase(kind, &s_params) {}

AirWing::~AirWing() {
    Cleanup();
    DeleteModel();
}

void AirWing::GetSeatTransform(Vector3 *position, Angle3 *rotation) {
    if (m_model) {
        Matrix34 *matrix = m_model->GetFrameMatrix(0);
        if (position) {
            *position = GetTranslation(matrix);
        }
        if (rotation) {
            Vector3 up(matrix->TransformDirection(Vector3(0.0f, 1.0f, 0.0f)));
            Vector3 forward(matrix->TransformDirection(Vector3(0.0f, 0.0f, -1.0f)));
            *rotation = ForwardUpToRotation(&forward, &up, ROTATE_ORDER_ZXY);
        }
    }
}

void AirWing::OnStart() {
    SetMaxHealth(14.0f);
    SetHealth(14.0f);
    CreateModel();
    SetupAttack();
    m_flags.Clear();
    m_forwardAccel = 0.0f;

    ResourceManager *resources = ResourceManager::Instance();
    void *collision = resources->GetData(RESOURCE_VEHICLE, VehicleFile::VH_COL_AIRWING1_CCL);

    CreateRideColli(collision);
    CreateHitColli(resources->GetData(RESOURCE_VEHICLE, VehicleFile::VH_COL_AIRWING2_CCL));
}

void AirWing::OnCommand(CharCommand *command) {
    BirdBase::OnCommand(command);
}

void AirWing::CreateModel() {
    if (m_model) {
        DeleteModel();
    }
    m_model = new AirWingModel(this);
    m_model->ChangeState(BirdModelBase::STATE_IDLE);
    if (m_vehicleEffect) {
        static_cast<Effect *>(m_vehicleEffect)->SetMatrix(m_model->GetFrameMatrix(0));
    }
}

void AirWing::Initialize() {
    printf("%s::Initialize\n", s_name);
    SetAvailable(Kind::AirWing);
    AirWingModel::LoadResources();
    RequestResourceByIndex(VehicleFile::VH_COL_AIRWING1_CCL, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::VH_COL_AIRWING2_CCL, REQUEST_FILE);
}

void AirWing::Finalize() {
    printf("%s::Finalize\n", s_name);
}

TVehicleBase *AirWing::Create(Kind::Id kind) {
    return new AirWing(kind);
}

} // namespace BirdBase
} // namespace Vehicle

GadgetTypeInfo g_airWingGadgetTypeInfo = {
    Vehicle::BirdBase::AirWing::s_name,
    Vehicle::BirdBase::AirWing::Initialize,
    Vehicle::BirdBase::AirWing::Finalize,
    0,
    0,
    0x80,
    0x4D,
    4,
    0,
    0,
    0,
};

const Vehicle::Description g_airWingDescription = {
    Vehicle::BirdBase::AirWing::s_name,
    Vehicle::BirdBase::AirWing::Create,
};
