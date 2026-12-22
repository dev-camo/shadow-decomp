/* Vehicle::BirdBase::AirWing (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include <cstdio>
#include "Game/AirWing.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/VehicleTask.h"
#include "Game/fn_8006_resource_list.h"

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the dynamic startup initializers of
 * the first two float fields (15.0f and 14.0f) of lbl_8053B5E8. Plain float literals fold into
 * static .data without emitting the stfsu/stfs stores in __sinit_AirWing_cpp (0x14 vs 0x28 bytes).
 * Revisit when the original startup initializer expression or type is recovered. */
static UnkBirdBaseParams_8053B5E8 lbl_8053B5E8 = {
    UnkStartupFloat_800E2570(15.0f).value,
    UnkStartupFloat_800E2570(14.0f).value,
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

const char *Vehicle::BirdBase::AirWing::s_name = "AirWing";

namespace Vehicle {
namespace BirdBase {

inline AirWing::AirWing(int type) : BirdBase(type, &lbl_8053B5E8) {}

AirWing::~AirWing() {
    fn_802CAD5C();
    DeleteModel();
}

void AirWing::GetPosition(Fn8040Vector3 *position, UnkRotation3 *rotation) {
    if (m_model != 0) {
        Fn8040Matrix34 *matrix = m_model->fn_802C8FC4(0);
        if (position != 0) {
            *position = fn_8040FB08(matrix);
        }
        if (rotation != 0) {
            Fn8040Vector3 up(fn_8040B618(*matrix, Fn8040Vector3(0.0f, 1.0f, 0.0f)));
            Fn8040Vector3 forward(fn_8040B618(*matrix, Fn8040Vector3(0.0f, 0.0f, -1.0f)));
            *rotation = fn_8040F5F4(&forward, &up, 2);
        }
    }
}

void AirWing::fn_801B634C() {
    fn_801B6570(14.0f);
    fn_801B6504(14.0f);
    CreateModel();
    fn_802CAD60();
    field_0x9C.Clear();
    field_0xEC = 0.0f;

    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    void *collision = resources->GetData(RESOURCE_VEHICLE, 0x53);

    fn_801B641C(collision);
    fn_801B64B8(resources->GetData(RESOURCE_VEHICLE, 0x54));
}

void AirWing::OnCommand(CharCommand *command) {
    BirdBase::OnCommand(command);
}

void AirWing::CreateModel() {
    if (m_model != 0) {
        DeleteModel();
    }
    m_model = new AirWingModel(this);
    m_model->fn_802C9044(0);
    if (field_0x74 != 0) {
        fn_8034F250(field_0x74, m_model->fn_802C8FC4(0));
    }
}

void AirWing::Initialize() {
    printf("%s::Initialize\n", s_name);
    fn_801B4850(8);
    fn_801B4204();
    fn_8006B50C(0x53, 0);
    fn_8006B50C(0x54, 0);
}

void AirWing::Finalize() {
    printf("%s::Finalize\n", s_name);
}

TVehicleBase *AirWing::Create(int type) {
    return new AirWing(type);
}

} // namespace BirdBase
} // namespace Vehicle

GadgetTypeInfo lbl_8053B644 = {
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

Vehicle::VehicleTypeInfo lbl_805E8464 = {
    Vehicle::BirdBase::AirWing::s_name,
    Vehicle::BirdBase::AirWing::Create,
};
