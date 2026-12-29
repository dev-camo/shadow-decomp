/* Vehicle::TVehicleCar (Kind::NormalCar through Kind::Bike), with the data, gadget descriptor and
 * vehicle description of each kind. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/TVehicleCar.h"

#include "Game/CharCommand.h"
#include "Game/SetClumpWorld.h"
#include "Game/TVehicleCarMove.h"
#include "Game/Vehicle.h"
#include "Game/ResourceManager.h"
#include "Game/UnkString_8004F888.h"
#include "Game/MotionBinding.h"
#include "Game/LandManager.h"
#include "Game/Random.h"
#include "Game/ResourceRequest.h"
#include "Game/MotionControl.h"
#include "boost/shared_ptr.hpp"
#include "rw/rpworld.h"
#include <cstdio>
#include <cstring>

using namespace Vehicle;

namespace Vehicle {

const VehicleCarKindData g_vehicleCarKindData[4] = {
    {
        0x60,
        {8},
        {{34, WORLD_OL, -1, -1, true, false},
         {38, WORLD_OL, -1, -1, true, false},
         {-1, WORLD_OL, -1, -1, true, false}},
        {
            {{31, WORLD_OL, -1, -1, true, true},
             {35, WORLD_G, -1, -1, true, false},
             {39, WORLD_K, -1, -1, true, false}},
            {{32, WORLD_OL, 8, 1, true, true},
             {36, WORLD_G, -1, -1, true, false},
             {40, WORLD_K, -1, -1, true, false}},
            {{33, WORLD_OL, 9, 2, true, true},
             {37, WORLD_G, -1, -1, true, false},
             {41, WORLD_K, -1, -1, true, false}},
        },
        {{true, 1, 2},
         {true, 1, 1},
         {true, 1, 4},
         {true, 1, 3},
         {true, 1, 12},
         {true, 1, 11},
         {true, 1, 14},
         {true, 1, 13},
         {true, 0, 15},
         {true, 0, 10},
         {false, 1, 20},
         {true, -1, -1}},
    },
    {
        0x63,
        {13},
        {{51, WORLD_OL, -1, -1, true, false},
         {55, WORLD_OL, -1, -1, true, false},
         {-1, WORLD_OL, -1, -1, true, false}},
        {
            {{48, WORLD_OL, -1, -1, true, true},
             {52, WORLD_G, -1, -1, true, false},
             {56, WORLD_K, -1, -1, true, false}},
            {{49, WORLD_OL, 13, 1, true, true},
             {53, WORLD_G, -1, -1, true, false},
             {57, WORLD_K, -1, -1, true, false}},
            {{50, WORLD_OL, 14, 2, true, true},
             {54, WORLD_G, -1, -1, true, false},
             {58, WORLD_K, -1, -1, true, false}},
        },
        {{true, 1, 2},
         {true, 1, 1},
         {true, 1, 4},
         {true, 1, 3},
         {true, 1, 12},
         {true, 1, 11},
         {true, 1, 14},
         {true, 1, 13},
         {true, 0, 15},
         {true, 0, 10},
         {false, 1, 20},
         {true, -1, -1}},
    },
    {
        0x62,
        {18},
        {{71, WORLD_O, -1, -1, true, false},
         {75, WORLD_OL, -1, -1, true, false},
         {-1, WORLD_OL, -1, -1, true, false}},
        {
            {{68, WORLD_OL, -1, -1, true, true},
             {72, WORLD_G, -1, -1, true, false},
             {-1, WORLD_K, -1, -1, true, false}},
            {{69, WORLD_OL, 18, 1, true, true},
             {73, WORLD_G, -1, -1, true, false},
             {-1, WORLD_K, -1, -1, true, false}},
            {{70, WORLD_OL, 19, 2, true, true},
             {74, WORLD_G, -1, -1, true, false},
             {-1, WORLD_K, -1, -1, true, false}},
        },
        {{true, 1, 2},
         {true, 1, 1},
         {true, 1, 4},
         {true, 1, 3},
         {true, 1, 12},
         {true, 1, 11},
         {true, 1, 14},
         {true, 1, 13},
         {true, 0, 15},
         {true, 0, 10},
         {false, 1, 20},
         {true, -1, -1}},
    },
    {
        0x5E,
        {20},
        {{76, WORLD_OL, -1, -1, true, false},
         {80, WORLD_OL, -1, -1, true, false},
         {77, WORLD_G, -1, -1, true, false}},
        {
            {{-1, WORLD_G, -1, -1, true, true},
             {79, WORLD_G, -1, -1, true, false},
             {78, WORLD_K, -1, -1, true, false}},
            {{-1, WORLD_G, -1, -1, true, true},
             {79, WORLD_G, -1, -1, true, false},
             {78, WORLD_K, -1, -1, true, false}},
            {{-1, WORLD_G, -1, -1, true, true},
             {79, WORLD_G, -1, -1, true, false},
             {78, WORLD_K, -1, -1, true, false}},
        },
        {{true, 1, 2},
         {true, 1, 1},
         {true, 1, 4},
         {true, 1, 3},
         {true, 1, 12},
         {true, 1, 11},
         {true, 1, 14},
         {true, 1, 13},
         {true, 0, 15},
         {true, 0, 10},
         {false, 1, 20},
         {true, 0, 7}},
    },
};

static void InitializeNormalCar();
static void InitializeOpenCar();
static void InitializeArmedCar();
static void InitializeBike();
static void FinalizeNormalCar();
static void FinalizeOpenCar();
static void FinalizeArmedCar();
static void FinalizeBike();

} // namespace Vehicle

/* The gadget type descriptors and vehicle descriptions of the car kinds. For Kind::NormalCar the
 * gadget name is "Noraml Car" and the vehicle name is "Normal Car". */
VehicleCarKindInfo g_vehicleCarKindInfo[4] = {
    {
        {"Noraml Car", InitializeNormalCar, FinalizeNormalCar, 0, 0, 0, 0x46, 1, 0, 0xA, 0},
        {"Normal Car", TVehicleCar::Create},
    },
    {
        {"Open Car", InitializeOpenCar, FinalizeOpenCar, 0, 0, 0, 0x47, 1, 0, 0xA, 0},
        {"Open Car", TVehicleCar::Create},
    },
    {
        {"Armed Car", InitializeArmedCar, FinalizeArmedCar, 0, 0, 0, 0x48, 1, 0, 0xA, 0},
        {"Armed Car", TVehicleCar::Create},
    },
    {
        {"Bike", InitializeBike, FinalizeBike, 0, 0, 0, 0x49, 1, 0, 0xA, 0},
        {"Bike", TVehicleCar::Create},
    },
};

namespace Vehicle {

TVehicleCar::TVehicleCar(Kind::Id kind) : TVehicleBase(kind), m_started(0) {
    memset(&m_models, 0, sizeof(m_models));
    fn_801B91A4();
    m_move = boost::shared_ptr<TVehicleCarMove>(
        new TVehicleCarMove(this, TVehicleCarMove::GetCarIndex(kind)));
    m_rotateOrder = ROTATE_ORDER_YXZ;
}

TVehicleCar::~TVehicleCar() {
    fn_801B9184();
}

void TVehicleCar::OnCommand(CharCommand *command) {
    /* The description is copied into name and never used; the call (USA (GUPE8P) 0x801B93CC), the
     * copy and the destructions remain in the code. */
    std::string name = command->GetDescription();

    m_move->fn_801BDD84(command);
    if ((command->m_flags & CharCommand::FLAG_RECEIVED) != 0) {
        return;
    }
    ForwardCommandToDriver(command);
}

void TVehicleCar::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    TVehicleBase::SetTransform(position, rotation);
    m_move->fn_801BABF8(position, rotation);
}

void TVehicleCar::Update(float dt) {
    if (m_started == 0) {
        m_move->fn_801BF52C();
        m_started = 1;
    }

    m_move->fn_801BE8B0(dt);
    m_move->fn_801BDFA8();
    TVehicleBase::SetTransform(&m_move->m_bodies[0].m_position, &m_move->m_bodies[0].m_rotation);
}

void TVehicleCar::GetSeatTransform(Vector3 *position, Angle3 *rotation) {
    if (position != 0) {
        *position = m_move->fn_801B92D8()->m_position;
    }
    if (rotation != 0) {
        *rotation = m_move->fn_801B92D8()->m_rotation;
    }
}

void TVehicleCar::StartDriving(const boost::weak_ptr<CharInfo> &character) {
    TVehicleBase::StartDriving(character);
    m_move->fn_801BEE58(2, 0);
}

void TVehicleCar::StopDriving() {
    TVehicleBase::StopDriving();
    m_move->fn_801BEE58(1, 0);
}

void TVehicleCar::fn_801B91A4() {
    fn_801B9184();
    field_0x170 = RandomInt(5);
    fn_801B90FC();
    fn_801B90C0(0);
}

void TVehicleCar::fn_801B9184() {
    fn_801B9078();
}

void TVehicleCar::fn_801B90FC() {
    ResourceManager *resources = ResourceManager::Instance();
    const VehicleCarKindData &data = g_vehicleCarKindData[GetKind() - Kind::NormalCar];

    if (data.m_boneData[0] >= 0) {
        m_models.m_boneIds[0] = resources->GetBoneId(RESOURCE_VEHICLE, data.m_boneData[0]);
    }
    if (data.m_motionData > 0) {
        m_models.m_motionBase = resources->GetMotionId(RESOURCE_VEHICLE, data.m_motionData);
    }
}

void TVehicleCar::fn_801B90C0(int row) {
    fn_801B8E90();
    fn_801B8C68(row);
}

void TVehicleCar::fn_801B9078() {
    fn_801B8BB4();
    for (int row = 0; row < 3; row++) {
        fn_801B8AFC(row);
    }
}

void TVehicleCar::fn_801B8F04(int index) {
    ResourceManager *resources = ResourceManager::Instance();
    const VehicleCarKindData &data = g_vehicleCarKindData[GetKind() - Kind::NormalCar];

    if (m_models.m_body[index].m_clump == 0) {
        if (data.m_body[index].m_model >= 0) {
            RpClump *clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_VEHICLE, data.m_body[index].m_model));
            if (clump != 0) {
                m_models.m_body[index].m_clump = RpClumpClone(clump);
                m_models.m_body[index].m_world =
                    LandManager::Instance()->GetWorld(data.m_body[index].m_world);
                SetClumpWorld(m_models.m_body[index].m_world, m_models.m_body[index].m_clump);

                if (data.m_body[index].m_motion >= 0) {
                    u32 motion = m_models.m_motionBase + data.m_body[index].m_motion;
                    /* Original bug: the bank is indexed with the model's index (see
                     * VehicleCarModels). */
                    m_models.m_body[index].m_motion =
                        stMtnCreatePlayWork(m_models.m_boneIds[index], 1);
                    stMtnRequestSingleMotion(m_models.m_body[index].m_motion, motion);
                    m_models.m_body[index].m_motionBinding = new MotionBinding(
                        m_models.m_body[index].m_clump, m_models.m_body[index].m_motion);
                } else {
                    m_models.m_body[index].m_motionBinding = 0;
                    m_models.m_body[index].m_motion = 0;
                }
            }
        }
    }
}

void TVehicleCar::fn_801B8E90() {
    const VehicleCarKindData &data = g_vehicleCarKindData[GetKind() - Kind::NormalCar];

    for (int index = 0; index < 3; index++) {
        if (data.m_body[index].m_enabled) {
            fn_801B8F04(index);
        }
    }
}

void TVehicleCar::fn_801B8CEC(int row, int index) {
    ResourceManager *resources = ResourceManager::Instance();
    const VehicleCarKindData &data = g_vehicleCarKindData[GetKind() - Kind::NormalCar];

    if (m_models.m_parts[row][index].m_clump == 0) {
        if (data.m_parts[row][index].m_model >= 0) {
            RpClump *clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_VEHICLE, data.m_parts[row][index].m_model));
            if (clump != 0) {
                m_models.m_parts[row][index].m_clump = RpClumpClone(clump);
                m_models.m_parts[row][index].m_world =
                    LandManager::Instance()->GetWorld(data.m_parts[row][index].m_world);
                SetClumpWorld(m_models.m_parts[row][index].m_world,
                              m_models.m_parts[row][index].m_clump);

                if (data.m_parts[row][index].m_motion >= 0) {
                    u32 motion = m_models.m_motionBase + data.m_parts[row][index].m_motion;
                    /* Original bug: the bank is indexed with the model's index (see
                     * VehicleCarModels). */
                    m_models.m_parts[row][index].m_motion =
                        stMtnCreatePlayWork(m_models.m_boneIds[index], 1);
                    stMtnRequestSingleMotion(m_models.m_parts[row][index].m_motion, motion);
                    m_models.m_parts[row][index].m_motionBinding =
                        new MotionBinding(m_models.m_parts[row][index].m_clump,
                                          m_models.m_parts[row][index].m_motion);
                } else {
                    m_models.m_parts[row][index].m_motionBinding = 0;
                    m_models.m_parts[row][index].m_motion = 0;
                }
            }
        }
    }
}

void TVehicleCar::fn_801B8C68(int row) {
    const VehicleCarKindData &data = g_vehicleCarKindData[GetKind() - Kind::NormalCar];

    for (int index = 0; index < 3; index++) {
        if (data.m_parts[row][index].m_enabled) {
            fn_801B8CEC(row, index);
        }
    }
}

inline void TVehicleCar::ReleaseBodyModel(int index) {
    if (m_models.m_body[index].m_clump != 0) {
        if (m_models.m_body[index].m_motionBinding != 0) {
            delete m_models.m_body[index].m_motionBinding;
            m_models.m_body[index].m_motionBinding = 0;
        }
        if (m_models.m_body[index].m_motion != 0) {
            stMtnDestroyPlayWork(m_models.m_body[index].m_motion);
            m_models.m_body[index].m_motion = 0;
        }
        m_models.m_body[index].m_world = 0;

        RpWorld *world = RpClumpGetWorld(m_models.m_body[index].m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_models.m_body[index].m_clump);
        }
        RpClumpDestroy(m_models.m_body[index].m_clump);
        m_models.m_body[index].m_clump = 0;
    }
}

void TVehicleCar::fn_801B8BB4() {
    for (int index = 0; index < 3; index++) {
        ReleaseBodyModel(index);
    }
}

inline void TVehicleCar::ReleasePartModel(int row, int index) {
    if (m_models.m_parts[row][index].m_clump != 0) {
        if (m_models.m_parts[row][index].m_motionBinding != 0) {
            delete m_models.m_parts[row][index].m_motionBinding;
            m_models.m_parts[row][index].m_motionBinding = 0;
        }
        if (m_models.m_parts[row][index].m_motion != 0) {
            stMtnDestroyPlayWork(m_models.m_parts[row][index].m_motion);
            m_models.m_parts[row][index].m_motion = 0;
        }
        m_models.m_parts[row][index].m_world = 0;

        RpWorld *world = RpClumpGetWorld(m_models.m_parts[row][index].m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_models.m_parts[row][index].m_clump);
        }
        RpClumpDestroy(m_models.m_parts[row][index].m_clump);
        m_models.m_parts[row][index].m_clump = 0;
    }
}

void TVehicleCar::fn_801B8AFC(int row) {
    for (int index = 0; index < 3; index++) {
        ReleasePartModel(row, index);
    }
}

/* The first hooks of the car kinds' descriptors (names inferred). */
static void InitializeNormalCar() {
    TVehicleCarMove::fn_801BF7C0(Kind::NormalCar);
    TVehicleCar::Initialize(Kind::NormalCar);
}

static void InitializeOpenCar() {
    TVehicleCarMove::fn_801BF7C0(Kind::OpenCar);
    TVehicleCar::Initialize(Kind::OpenCar);
}

static void InitializeArmedCar() {
    TVehicleCarMove::fn_801BF7C0(Kind::ArmedCar);
    TVehicleCar::Initialize(Kind::ArmedCar);
}

static void InitializeBike() {
    TVehicleCarMove::fn_801BF7C0(Kind::Bike);
    TVehicleCar::Initialize(Kind::Bike);
}

void TVehicleCar::Initialize(Kind::Id kind) {
    int i;
    int index;
    int row;

    printf("%s::Initialize\n", g_vehicleCarKindInfo[kind - Kind::NormalCar].m_gadget.name);
    SetAvailable(kind);
    UnkCarResources::Instance()->fn_801B98F0();

    //! @bug The original reads two words past the only bone index. Use the fields
    //! that follow it to keep the same requests in the same order.
#ifdef SHADOW_MATCHING
    for (i = 0; i < 3; i++) {
        if (g_vehicleCarKindData[kind - Kind::NormalCar].m_boneData[i] >= 0) {
            RequestResourceByIndex(g_vehicleCarKindData[kind - Kind::NormalCar].m_boneData[i],
                                   REQUEST_FILE);
        }
    }
#else
    const VehicleCarKindData &data = g_vehicleCarKindData[kind - Kind::NormalCar];
    s32 files[3];
    files[0] = data.m_boneData[0];
    files[1] = data.m_body[0].m_model;
    files[2] = data.m_body[0].m_world;
    for (i = 0; i < 3; i++) {
        if (files[i] >= 0) {
            RequestResourceByIndex(files[i], REQUEST_FILE);
        }
    }
#endif
    RequestResourceByIndex(g_vehicleCarKindData[kind - Kind::NormalCar].m_motionData, REQUEST_FILE);

    /* Unlike the loaders, the original reads each s32 field once here (into a register), so these
     * copy it to a local (see VehicleCarModelData). */
    for (row = 0; row < 3; row++) {
        for (index = 0; index < 3; index++) {
            s32 model = g_vehicleCarKindData[kind - Kind::NormalCar].m_parts[row][index].m_model;
            if (model >= 0) {
                RequestResourceByIndex(model, REQUEST_FILE);
            }
            s32 motionResource =
                g_vehicleCarKindData[kind - Kind::NormalCar].m_parts[row][index].m_motionResource;
            if (motionResource >= 0) {
                RequestResourceByIndex(motionResource, REQUEST_FILE);
            }
        }
    }

    for (index = 0; index < 3; index++) {
        s32 model = g_vehicleCarKindData[kind - Kind::NormalCar].m_body[index].m_model;
        if (model >= 0) {
            RequestResourceByIndex(model, REQUEST_FILE);
        }
    }
}

/* The second hooks of the car kinds' descriptors (names inferred). */
static void FinalizeNormalCar() {
    TVehicleCar::Finalize(Kind::NormalCar);
}

static void FinalizeOpenCar() {
    TVehicleCar::Finalize(Kind::OpenCar);
}

static void FinalizeArmedCar() {
    TVehicleCar::Finalize(Kind::ArmedCar);
}

static void FinalizeBike() {
    TVehicleCar::Finalize(Kind::Bike);
}

void TVehicleCar::Finalize(Kind::Id kind) {
    UnkCarResources::Instance()->fn_801B98E4();
    printf("%s::Finalize\n", g_vehicleCarKindInfo[kind - Kind::NormalCar].m_gadget.name);
}

TVehicleBase *TVehicleCar::Create(Kind::Id kind) {
    return new TVehicleCar(kind);
}

bool TVehicleCar::DisappearsWhenIdle() {
    return true;
}

} // namespace Vehicle
