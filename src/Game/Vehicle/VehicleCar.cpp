/* Vehicle::TVehicleCar (Kind::NormalCar through Kind::Bike), with the data, gadget descriptor and
 * vehicle description of each kind. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first).
 *
 * The file name is inferred from the class and leaves out its T. The releases link most files
 * folder by folder, in alphabetical order inside a folder, and most files of such classes stand
 * where their names belong without the T. In USA (GUPE8P) VehicleAttack.cpp starts at 0x801B4C44,
 * this file at 0x801B8784 and VehicleCollision.cpp at 0x801BFB70, and the North American Xbox
 * release has them in the same order (functions at 0x23E1F0, 0x241360 and 0x248800). */
#include "Game/Vehicle/VehicleCar.h"

#include "Game/Common/CharCommand.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Vehicle/VehicleCarMove.h"
#include "Game/Vehicle/Vehicle.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/System/LandManager.h"
#include "Game/Math/Random.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Vehicle/VehicleFile.h"
#include "boost/shared_ptr.hpp"
#include "rw/rpworld.h"
#include <cstdio>
#include <cstring>
#include <string>

using namespace Vehicle;

namespace Vehicle {

const VehicleCarKindData g_vehicleCarKindData[4] = {
    {
        VehicleFile::GUN_JEEP_MTP,
        {VehicleFile::JEEPBODYDAMAGE1_BON},
        {{VehicleFile::JEEPHANDLE_DFF, WORLD_OL, -1, -1, true, false},
         {VehicleFile::JEEPTIRES_DFF, WORLD_OL, -1, -1, true, false},
         {-1, WORLD_OL, -1, -1, true, false}},
        {
            {{VehicleFile::JEEPBODYDAMAGE0_DFF, WORLD_OL, -1, -1, true, true},
             {VehicleFile::JEEPLIGHTSDAMAGE0_DFF, WORLD_G, -1, -1, true, false},
             {VehicleFile::JEEPTLIGHTSOFFDAMAGE0_DFF, WORLD_K, -1, -1, true, false}},
            {{VehicleFile::JEEPBODYDAMAGE1_DFF, WORLD_OL, VehicleFile::JEEPBODYDAMAGE1_BON, 1, true,
              true},
             {VehicleFile::JEEPLIGHTSDAMAGE1_DFF, WORLD_G, -1, -1, true, false},
             {VehicleFile::JEEPTLIGHTSOFFDAMAGE1_DFF, WORLD_K, -1, -1, true, false}},
            {{VehicleFile::JEEPBODYDAMAGE2_DFF, WORLD_OL, VehicleFile::JEEPBODYDAMAGE2_BON, 2, true,
              true},
             {VehicleFile::JEEPLIGHTSDAMAGE2_DFF, WORLD_G, -1, -1, true, false},
             {VehicleFile::JEEPTLIGHTSOFFDAMAGE2_DFF, WORLD_K, -1, -1, true, false}},
        },
        {{true, CAR_COMMON_MODEL_TIRES, 2},
         {true, CAR_COMMON_MODEL_TIRES, 1},
         {true, CAR_COMMON_MODEL_TIRES, 4},
         {true, CAR_COMMON_MODEL_TIRES, 3},
         {true, CAR_COMMON_MODEL_TIRES, 12},
         {true, CAR_COMMON_MODEL_TIRES, 11},
         {true, CAR_COMMON_MODEL_TIRES, 14},
         {true, CAR_COMMON_MODEL_TIRES, 13},
         {true, CAR_COMMON_MODEL_HANDLE, 15},
         {true, CAR_COMMON_MODEL_HANDLE, 10},
         {false, CAR_DAMAGE_MODEL_LIGHTS, 20},
         {true, -1, -1}},
    },
    {
        VehicleFile::OPENCAR_MTP,
        {VehicleFile::OPENCARBODYDAMAGE1_BON},
        {{VehicleFile::OPENCARHANDLE_DFF, WORLD_OL, -1, -1, true, false},
         {VehicleFile::OPENCARTIRES_DFF, WORLD_OL, -1, -1, true, false},
         {-1, WORLD_OL, -1, -1, true, false}},
        {
            {{VehicleFile::OPENCARBODYDAMAGE0_DFF, WORLD_OL, -1, -1, true, true},
             {VehicleFile::OPENCARLIGHTSDAMAGE0_DFF, WORLD_G, -1, -1, true, false},
             {VehicleFile::OPENCARTLIGHTOFFDAMAGE0_DFF, WORLD_K, -1, -1, true, false}},
            {{VehicleFile::OPENCARBODYDAMAGE1_DFF, WORLD_OL, VehicleFile::OPENCARBODYDAMAGE1_BON, 1,
              true, true},
             {VehicleFile::OPENCARLIGHTSDAMAGE1_DFF, WORLD_G, -1, -1, true, false},
             {VehicleFile::OPENCARTLIGHTOFFDAMAGE1_DFF, WORLD_K, -1, -1, true, false}},
            {{VehicleFile::OPENCARBODYDAMAGE2_DFF, WORLD_OL, VehicleFile::OPENCARBODYDAMAGE2_BON, 2,
              true, true},
             {VehicleFile::OPENCARLIGHTSDAMAGE2_DFF, WORLD_G, -1, -1, true, false},
             {VehicleFile::OPENCARTLIGHTOFFDAMAGE2_DFF, WORLD_K, -1, -1, true, false}},
        },
        {{true, CAR_COMMON_MODEL_TIRES, 2},
         {true, CAR_COMMON_MODEL_TIRES, 1},
         {true, CAR_COMMON_MODEL_TIRES, 4},
         {true, CAR_COMMON_MODEL_TIRES, 3},
         {true, CAR_COMMON_MODEL_TIRES, 12},
         {true, CAR_COMMON_MODEL_TIRES, 11},
         {true, CAR_COMMON_MODEL_TIRES, 14},
         {true, CAR_COMMON_MODEL_TIRES, 13},
         {true, CAR_COMMON_MODEL_HANDLE, 15},
         {true, CAR_COMMON_MODEL_HANDLE, 10},
         {false, CAR_DAMAGE_MODEL_LIGHTS, 20},
         {true, -1, -1}},
    },
    {
        VehicleFile::GUN_SOKO_MTP,
        {VehicleFile::SOKOBODYDANAGE1_BON},
        {{VehicleFile::SOKOHANDLE_DFF, WORLD_O, -1, -1, true, false},
         {VehicleFile::SOKOTIRES_DFF, WORLD_OL, -1, -1, true, false},
         {-1, WORLD_OL, -1, -1, true, false}},
        {
            {{VehicleFile::SOKOBODYDANAGE0_DFF, WORLD_OL, -1, -1, true, true},
             {VehicleFile::SOKOLIGHTSDAMAGE0_DFF, WORLD_G, -1, -1, true, false},
             {-1, WORLD_K, -1, -1, true, false}},
            {{VehicleFile::SOKOBODYDANAGE1_DFF, WORLD_OL, VehicleFile::SOKOBODYDANAGE1_BON, 1, true,
              true},
             {VehicleFile::SOKOLIGHTSDAMAGE1_DFF, WORLD_G, -1, -1, true, false},
             {-1, WORLD_K, -1, -1, true, false}},
            {{VehicleFile::SOKOBODYDANAGE2_DFF, WORLD_OL, VehicleFile::SOKOBODYDANAGE2_BON, 2, true,
              true},
             {VehicleFile::SOKOLIGHTSDAMAGE2_DFF, WORLD_G, -1, -1, true, false},
             {-1, WORLD_K, -1, -1, true, false}},
        },
        {{true, CAR_COMMON_MODEL_TIRES, 2},
         {true, CAR_COMMON_MODEL_TIRES, 1},
         {true, CAR_COMMON_MODEL_TIRES, 4},
         {true, CAR_COMMON_MODEL_TIRES, 3},
         {true, CAR_COMMON_MODEL_TIRES, 12},
         {true, CAR_COMMON_MODEL_TIRES, 11},
         {true, CAR_COMMON_MODEL_TIRES, 14},
         {true, CAR_COMMON_MODEL_TIRES, 13},
         {true, CAR_COMMON_MODEL_HANDLE, 15},
         {true, CAR_COMMON_MODEL_HANDLE, 10},
         {false, CAR_DAMAGE_MODEL_LIGHTS, 20},
         {true, -1, -1}},
    },
    {
        VehicleFile::BIKE_MTP,
        {VehicleFile::VHBIKEGUNABODY_BON},
        {{VehicleFile::VHBIKEGUNABODY_DFF, WORLD_OL, -1, -1, true, false},
         {VehicleFile::VHBIKEGUNATYRE_DFF, WORLD_OL, -1, -1, true, false},
         {VehicleFile::VHBIKEGUNAHEADLIGHT_DFF, WORLD_G, -1, -1, true, false}},
        {
            {{-1, WORLD_G, -1, -1, true, true},
             {VehicleFile::VHBIKEGUNALIGHTON_DFF, WORLD_G, -1, -1, true, false},
             {VehicleFile::VHBIKEGUNALIGHTOFF_DFF, WORLD_K, -1, -1, true, false}},
            {{-1, WORLD_G, -1, -1, true, true},
             {VehicleFile::VHBIKEGUNALIGHTON_DFF, WORLD_G, -1, -1, true, false},
             {VehicleFile::VHBIKEGUNALIGHTOFF_DFF, WORLD_K, -1, -1, true, false}},
            {{-1, WORLD_G, -1, -1, true, true},
             {VehicleFile::VHBIKEGUNALIGHTON_DFF, WORLD_G, -1, -1, true, false},
             {VehicleFile::VHBIKEGUNALIGHTOFF_DFF, WORLD_K, -1, -1, true, false}},
        },
        {{true, CAR_COMMON_MODEL_TIRES, 2},
         {true, CAR_COMMON_MODEL_TIRES, 1},
         {true, CAR_COMMON_MODEL_TIRES, 4},
         {true, CAR_COMMON_MODEL_TIRES, 3},
         {true, CAR_COMMON_MODEL_TIRES, 12},
         {true, CAR_COMMON_MODEL_TIRES, 11},
         {true, CAR_COMMON_MODEL_TIRES, 14},
         {true, CAR_COMMON_MODEL_TIRES, 13},
         {true, CAR_COMMON_MODEL_HANDLE, 15},
         {true, CAR_COMMON_MODEL_HANDLE, 10},
         {false, CAR_DAMAGE_MODEL_LIGHTS, 20},
         {true, CAR_COMMON_MODEL_HANDLE, 7}},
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

TVehicleCar::TVehicleCar(Kind::Id kind) : TVehicleBase(kind), m_state(STATE_START) {
    memset(&m_models, 0, sizeof(m_models));
    SetupModels();
    m_move = boost::shared_ptr<TVehicleCarMove>(
        new TVehicleCarMove(this, TVehicleCarMove::GetCarType(kind)));
    m_rotateOrder = ROTATE_ORDER_YXZ;
}

TVehicleCar::~TVehicleCar() {
    CleanupModels();
}

void TVehicleCar::OnCommand(CharCommand *command) {
    /* The description is copied into name and never used; the call (USA (GUPE8P) 0x801B93CC), the
     * copy and the destructions remain in the code. */
    std::string name = command->GetDescription();

    m_move->OnCommand(command);
    if ((command->m_flags & CharCommand::FLAG_RECEIVED) != 0) {
        return;
    }
    ForwardCommandToDriver(command);
}

void TVehicleCar::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    TVehicleBase::SetTransform(position, rotation);
    m_move->Reset(position, rotation);
}

void TVehicleCar::Update(float dt) {
    if (m_state == STATE_START) {
        m_move->Start();
        m_state = STATE_RUNNING;
    }

    m_move->Update(dt);
    m_move->UpdateModels();
    TVehicleBase::SetTransform(&m_move->m_bodies[0].m_position, &m_move->m_bodies[0].m_rotation);
}

void TVehicleCar::GetSeatTransform(Vector3 *position, Angle3 *rotation) {
    if (position) {
        *position = m_move->GetSeatTransform()->m_position;
    }
    if (rotation) {
        *rotation = m_move->GetSeatTransform()->m_rotation;
    }
}

void TVehicleCar::StartDriving(const boost::weak_ptr<CharInfo> &character) {
    TVehicleBase::StartDriving(character);
    m_move->ChangeState(CAR_STATE_DRIVEN, 0);
}

void TVehicleCar::StopDriving() {
    TVehicleBase::StopDriving();
    m_move->ChangeState(CAR_STATE_IDLE, 0);
}

void TVehicleCar::SetupModels() {
    CleanupModels();
    field_0x170 = RandomInt(5);
    SetupMotionIds();
    LoadModels(CAR_DAMAGE_0);
}

void TVehicleCar::CleanupModels() {
    ReleaseModels();
}

void TVehicleCar::SetupMotionIds() {
    ResourceManager *resources = ResourceManager::Instance();
    const VehicleCarKindData &data = g_vehicleCarKindData[GetKind() - Kind::NormalCar];

    if (data.m_boneData[0] >= 0) {
        m_models.m_boneIds[0] = resources->GetBoneId(RESOURCE_VEHICLE, data.m_boneData[0]);
    }
    if (data.m_motionData > 0) {
        m_models.m_motionBase = resources->GetMotionId(RESOURCE_VEHICLE, data.m_motionData);
    }
}

void TVehicleCar::LoadModels(CarDamageLevel level) {
    LoadCommonModels();
    LoadDamageModels(level);
}

void TVehicleCar::ReleaseModels() {
    ReleaseCommonModels();
    for (int level = 0; level < CAR_DAMAGE_LEVEL_COUNT; level++) {
        ReleaseDamageModels(static_cast<CarDamageLevel>(level));
    }
}

void TVehicleCar::LoadCommonModel(CarCommonModel model) {
    ResourceManager *resources = ResourceManager::Instance();
    const VehicleCarKindData &data = g_vehicleCarKindData[GetKind() - Kind::NormalCar];

    if (m_models.m_commonModels[model].m_clump == 0) {
        if (data.m_commonModels[model].m_model >= 0) {
            RpClump *clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_VEHICLE, data.m_commonModels[model].m_model));
            if (clump) {
                m_models.m_commonModels[model].m_clump = RpClumpClone(clump);
                m_models.m_commonModels[model].m_world =
                    LandManager::Instance()->GetWorld(data.m_commonModels[model].m_world);
                SetClumpWorld(m_models.m_commonModels[model].m_world,
                              m_models.m_commonModels[model].m_clump);

                if (data.m_commonModels[model].m_motion >= 0) {
                    u32 motion = m_models.m_motionBase + data.m_commonModels[model].m_motion;
                    /* Original bug: the bank is indexed with the model's number (see
                     * VehicleCarModels). */
                    m_models.m_commonModels[model].m_motion =
                        stMtnCreatePlayWork(m_models.m_boneIds[model], 1);
                    stMtnRequestSingleMotion(m_models.m_commonModels[model].m_motion, motion);
                    m_models.m_commonModels[model].m_motionBinding =
                        new MotionBinding(m_models.m_commonModels[model].m_clump,
                                          m_models.m_commonModels[model].m_motion);
                } else {
                    m_models.m_commonModels[model].m_motionBinding = 0;
                    m_models.m_commonModels[model].m_motion = 0;
                }
            }
        }
    }
}

void TVehicleCar::LoadCommonModels() {
    const VehicleCarKindData &data = g_vehicleCarKindData[GetKind() - Kind::NormalCar];

    for (int model = 0; model < CAR_COMMON_MODEL_COUNT; model++) {
        if (data.m_commonModels[model].m_enabled) {
            LoadCommonModel(static_cast<CarCommonModel>(model));
        }
    }
}

void TVehicleCar::LoadDamageModel(CarDamageLevel level, CarDamageModel model) {
    ResourceManager *resources = ResourceManager::Instance();
    const VehicleCarKindData &data = g_vehicleCarKindData[GetKind() - Kind::NormalCar];

    if (m_models.m_damageModels[level][model].m_clump == 0) {
        if (data.m_damageModels[level][model].m_model >= 0) {
            RpClump *clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_VEHICLE, data.m_damageModels[level][model].m_model));
            if (clump) {
                m_models.m_damageModels[level][model].m_clump = RpClumpClone(clump);
                m_models.m_damageModels[level][model].m_world =
                    LandManager::Instance()->GetWorld(data.m_damageModels[level][model].m_world);
                SetClumpWorld(m_models.m_damageModels[level][model].m_world,
                              m_models.m_damageModels[level][model].m_clump);

                if (data.m_damageModels[level][model].m_motion >= 0) {
                    u32 motion = m_models.m_motionBase + data.m_damageModels[level][model].m_motion;
                    /* Original bug: the bank is indexed with the model's number (see
                     * VehicleCarModels). */
                    m_models.m_damageModels[level][model].m_motion =
                        stMtnCreatePlayWork(m_models.m_boneIds[model], 1);
                    stMtnRequestSingleMotion(m_models.m_damageModels[level][model].m_motion,
                                             motion);
                    m_models.m_damageModels[level][model].m_motionBinding =
                        new MotionBinding(m_models.m_damageModels[level][model].m_clump,
                                          m_models.m_damageModels[level][model].m_motion);
                } else {
                    m_models.m_damageModels[level][model].m_motionBinding = 0;
                    m_models.m_damageModels[level][model].m_motion = 0;
                }
            }
        }
    }
}

void TVehicleCar::LoadDamageModels(CarDamageLevel level) {
    const VehicleCarKindData &data = g_vehicleCarKindData[GetKind() - Kind::NormalCar];

    for (int model = 0; model < CAR_DAMAGE_MODEL_COUNT; model++) {
        if (data.m_damageModels[level][model].m_enabled) {
            LoadDamageModel(level, static_cast<CarDamageModel>(model));
        }
    }
}

inline void TVehicleCar::ReleaseCommonModel(CarCommonModel model) {
    if (m_models.m_commonModels[model].m_clump) {
        if (m_models.m_commonModels[model].m_motionBinding) {
            delete m_models.m_commonModels[model].m_motionBinding;
            m_models.m_commonModels[model].m_motionBinding = 0;
        }
        if (m_models.m_commonModels[model].m_motion) {
            stMtnDestroyPlayWork(m_models.m_commonModels[model].m_motion);
            m_models.m_commonModels[model].m_motion = 0;
        }
        m_models.m_commonModels[model].m_world = 0;

        RpWorld *world = RpClumpGetWorld(m_models.m_commonModels[model].m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_models.m_commonModels[model].m_clump);
        }
        RpClumpDestroy(m_models.m_commonModels[model].m_clump);
        m_models.m_commonModels[model].m_clump = 0;
    }
}

void TVehicleCar::ReleaseCommonModels() {
    for (int model = 0; model < CAR_COMMON_MODEL_COUNT; model++) {
        ReleaseCommonModel(static_cast<CarCommonModel>(model));
    }
}

inline void TVehicleCar::ReleaseDamageModel(CarDamageLevel level, CarDamageModel model) {
    if (m_models.m_damageModels[level][model].m_clump) {
        if (m_models.m_damageModels[level][model].m_motionBinding) {
            delete m_models.m_damageModels[level][model].m_motionBinding;
            m_models.m_damageModels[level][model].m_motionBinding = 0;
        }
        if (m_models.m_damageModels[level][model].m_motion) {
            stMtnDestroyPlayWork(m_models.m_damageModels[level][model].m_motion);
            m_models.m_damageModels[level][model].m_motion = 0;
        }
        m_models.m_damageModels[level][model].m_world = 0;

        RpWorld *world = RpClumpGetWorld(m_models.m_damageModels[level][model].m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_models.m_damageModels[level][model].m_clump);
        }
        RpClumpDestroy(m_models.m_damageModels[level][model].m_clump);
        m_models.m_damageModels[level][model].m_clump = 0;
    }
}

void TVehicleCar::ReleaseDamageModels(CarDamageLevel level) {
    for (int model = 0; model < CAR_DAMAGE_MODEL_COUNT; model++) {
        ReleaseDamageModel(level, static_cast<CarDamageModel>(model));
    }
}

/* The first hooks of the car kinds' descriptors (names inferred). */
static void InitializeNormalCar() {
    TVehicleCarMove::Initialize(Kind::NormalCar);
    TVehicleCar::Initialize(Kind::NormalCar);
}

static void InitializeOpenCar() {
    TVehicleCarMove::Initialize(Kind::OpenCar);
    TVehicleCar::Initialize(Kind::OpenCar);
}

static void InitializeArmedCar() {
    TVehicleCarMove::Initialize(Kind::ArmedCar);
    TVehicleCar::Initialize(Kind::ArmedCar);
}

static void InitializeBike() {
    TVehicleCarMove::Initialize(Kind::Bike);
    TVehicleCar::Initialize(Kind::Bike);
}

void TVehicleCar::Initialize(Kind::Id kind) {
    int i;
    int model;
    int level;

    printf("%s::Initialize\n", g_vehicleCarKindInfo[kind - Kind::NormalCar].m_gadget.name);
    SetAvailable(kind);
    CarDriverMotionsSingleton::Instance()->Request();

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
    files[1] = data.m_commonModels[0].m_model;
    files[2] = data.m_commonModels[0].m_world;
    for (i = 0; i < 3; i++) {
        if (files[i] >= 0) {
            RequestResourceByIndex(files[i], REQUEST_FILE);
        }
    }
#endif
    RequestResourceByIndex(g_vehicleCarKindData[kind - Kind::NormalCar].m_motionData, REQUEST_FILE);

    /* Unlike the loaders, the original reads each s32 field once here (into a register), so these
     * copy it to a local (see VehicleCarModelData). */
    for (level = 0; level < CAR_DAMAGE_LEVEL_COUNT; level++) {
        for (model = 0; model < CAR_DAMAGE_MODEL_COUNT; model++) {
            s32 modelData =
                g_vehicleCarKindData[kind - Kind::NormalCar].m_damageModels[level][model].m_model;
            if (modelData >= 0) {
                RequestResourceByIndex(modelData, REQUEST_FILE);
            }
            s32 boneData = g_vehicleCarKindData[kind - Kind::NormalCar]
                               .m_damageModels[level][model]
                               .m_boneData;
            if (boneData >= 0) {
                RequestResourceByIndex(boneData, REQUEST_FILE);
            }
        }
    }

    for (model = 0; model < CAR_COMMON_MODEL_COUNT; model++) {
        s32 modelData = g_vehicleCarKindData[kind - Kind::NormalCar].m_commonModels[model].m_model;
        if (modelData >= 0) {
            RequestResourceByIndex(modelData, REQUEST_FILE);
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
    CarDriverMotionsSingleton::Instance()->ClearRequest();
    printf("%s::Finalize\n", g_vehicleCarKindInfo[kind - Kind::NormalCar].m_gadget.name);
}

TVehicleBase *TVehicleCar::Create(Kind::Id kind) {
    return new TVehicleCar(kind);
}

bool TVehicleCar::DisappearsWhenIdle() {
    return true;
}

} // namespace Vehicle
