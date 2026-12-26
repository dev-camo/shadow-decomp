/* Vehicle::TVehicleCar, the car vehicles (vehicle kinds 1 to 4), with the data of each kind and the
 * descriptors of their gadget types and vehicle kinds. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/TVehicleCar.h"

#include "Game/CharCommand.h"
#include "Game/SetClumpWorld.h"
#include "Game/TVehicleCarMove.h"
#include "Game/ResourceManager.h"
#include "Game/UnkString_8004F888.h"
#include "Game/MotionBinding.h"
#include "Game/LandManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_random.h"
#include "Game/MotionControl.h"
#include "boost/shared_ptr.hpp"
#include "rw/rpworld.h"
#include <cstdio>
#include <cstring>

using namespace Vehicle;

namespace Vehicle {

const VehicleCarKindData lbl_804CDAF8[4] = {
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

static void fn_801B8AD0();
static void fn_801B8AA4();
static void fn_801B8A78();
static void fn_801B8A4C();
static void fn_801B88E4();
static void fn_801B88C0();
static void fn_801B889C();
static void fn_801B8878();

} // namespace Vehicle

/* The gadget type descriptors (layout in GadgetTypeInfo.h) and vehicle kind records of the car
 * kinds. The descriptor of kind 1 is named "Noraml Car", its record "Normal Car". */
VehicleCarKindInfo lbl_8053B948[4] = {
    {
        {"Noraml Car", fn_801B8AD0, fn_801B88E4, 0, 0, 0, 0x46, 1, 0, 0xA, 0},
        {"Normal Car", TVehicleCar::Create},
    },
    {
        {"Open Car", fn_801B8AA4, fn_801B88C0, 0, 0, 0, 0x47, 1, 0, 0xA, 0},
        {"Open Car", TVehicleCar::Create},
    },
    {
        {"Armed Car", fn_801B8A78, fn_801B889C, 0, 0, 0, 0x48, 1, 0, 0xA, 0},
        {"Armed Car", TVehicleCar::Create},
    },
    {
        {"Bike", fn_801B8A4C, fn_801B8878, 0, 0, 0, 0x49, 1, 0, 0xA, 0},
        {"Bike", TVehicleCar::Create},
    },
};

namespace Vehicle {

TVehicleCar::TVehicleCar(int kind) : TVehicleBase(kind), m_started(0) {
    memset(&m_models, 0, sizeof(m_models));
    fn_801B91A4();
    m_move = boost::shared_ptr<TVehicleCarMove>(
        new TVehicleCarMove(this, TVehicleCarMove::fn_801BA558(kind)));
    m_rotateOrder = ROTATE_ORDER_YXZ;
}

TVehicleCar::~TVehicleCar() {
    fn_801B9184();
}

void TVehicleCar::OnCommand(CharCommand *command) {
    /* The command's text is copied into name and never used; the call (USA (GUPE8P) 0x801B93CC),
     * the copy and the destructions remain in the code. */
    std::string name = command->fn_801D9CB0();

    m_move->fn_801BDD84(command);
    if ((command->m_flags & CharCommand::FLAG_RECEIVED) != 0) {
        return;
    }
    fn_801B6860(command);
}

void TVehicleCar::SetPosition(const Vector3 *position, const UnkRotation3 *rotation) {
    TVehicleBase::SetPosition(position, rotation);
    m_move->fn_801BABF8(position, rotation);
}

void TVehicleCar::Update(float dt) {
    if (m_started == 0) {
        m_move->fn_801BF52C();
        m_started = 1;
    }

    m_move->fn_801BE8B0(dt);
    m_move->fn_801BDFA8();
    TVehicleBase::SetPosition(&m_move->m_bodies[0].m_position, &m_move->m_bodies[0].m_rotation);
}

void TVehicleCar::GetPosition(Vector3 *position, UnkRotation3 *rotation) {
    if (position != 0) {
        *position = m_move->fn_801B92D8()->m_position;
    }
    if (rotation != 0) {
        *rotation = m_move->fn_801B92D8()->m_rotation;
    }
}

void TVehicleCar::fn_801B62C4(const boost::weak_ptr<CharInfo> &character) {
    TVehicleBase::fn_801B62C4(character);
    m_move->fn_801BEE58(2, 0);
}

void TVehicleCar::fn_801B6254() {
    TVehicleBase::fn_801B6254();
    m_move->fn_801BEE58(1, 0);
}

void TVehicleCar::fn_801B91A4() {
    fn_801B9184();
    field_0x170 = fn_8040EA90(5);
    fn_801B90FC();
    fn_801B90C0(0);
}

void TVehicleCar::fn_801B9184() {
    fn_801B9078();
}

void TVehicleCar::fn_801B90FC() {
    ResourceManager *resources = ResourceManager::Instance();
    const VehicleCarKindData &data = lbl_804CDAF8[fn_801B6938() - 1];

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
    const VehicleCarKindData &data = lbl_804CDAF8[fn_801B6938() - 1];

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
    const VehicleCarKindData &data = lbl_804CDAF8[fn_801B6938() - 1];

    for (int index = 0; index < 3; index++) {
        if (data.m_body[index].m_enabled) {
            fn_801B8F04(index);
        }
    }
}

void TVehicleCar::fn_801B8CEC(int row, int index) {
    ResourceManager *resources = ResourceManager::Instance();
    const VehicleCarKindData &data = lbl_804CDAF8[fn_801B6938() - 1];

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
    const VehicleCarKindData &data = lbl_804CDAF8[fn_801B6938() - 1];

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

/* The first hooks of the car kinds' descriptors (placeholder names). */
static void fn_801B8AD0() {
    TVehicleCarMove::fn_801BF7C0(1);
    TVehicleCar::Initialize(1);
}

static void fn_801B8AA4() {
    TVehicleCarMove::fn_801BF7C0(2);
    TVehicleCar::Initialize(2);
}

static void fn_801B8A78() {
    TVehicleCarMove::fn_801BF7C0(3);
    TVehicleCar::Initialize(3);
}

static void fn_801B8A4C() {
    TVehicleCarMove::fn_801BF7C0(4);
    TVehicleCar::Initialize(4);
}

void TVehicleCar::Initialize(int kind) {
    int i;
    int index;
    int row;

    printf("%s::Initialize\n", lbl_8053B948[kind - 1].m_gadget.name);
    fn_801B4850(kind);
    UnkCarResources::Instance()->fn_801B98F0();

    /* Original bug: m_boneData has one element (see VehicleCarKindData). */
    for (i = 0; i < 3; i++) {
        if (lbl_804CDAF8[kind - 1].m_boneData[i] >= 0) {
            RequestResourceByIndex(lbl_804CDAF8[kind - 1].m_boneData[i], REQUEST_FILE);
        }
    }
    RequestResourceByIndex(lbl_804CDAF8[kind - 1].m_motionData, REQUEST_FILE);

    /* Unlike the loaders, the original reads each s32 field once here (into a register), so these
     * copy it to a local (see VehicleCarModelData). */
    for (row = 0; row < 3; row++) {
        for (index = 0; index < 3; index++) {
            s32 model = lbl_804CDAF8[kind - 1].m_parts[row][index].m_model;
            if (model >= 0) {
                RequestResourceByIndex(model, REQUEST_FILE);
            }
            s32 motionResource = lbl_804CDAF8[kind - 1].m_parts[row][index].m_motionResource;
            if (motionResource >= 0) {
                RequestResourceByIndex(motionResource, REQUEST_FILE);
            }
        }
    }

    for (index = 0; index < 3; index++) {
        s32 model = lbl_804CDAF8[kind - 1].m_body[index].m_model;
        if (model >= 0) {
            RequestResourceByIndex(model, REQUEST_FILE);
        }
    }
}

/* The second hooks of the car kinds' descriptors (placeholder names). */
static void fn_801B88E4() {
    TVehicleCar::Finalize(1);
}

static void fn_801B88C0() {
    TVehicleCar::Finalize(2);
}

static void fn_801B889C() {
    TVehicleCar::Finalize(3);
}

static void fn_801B8878() {
    TVehicleCar::Finalize(4);
}

void TVehicleCar::Finalize(int kind) {
    UnkCarResources::Instance()->fn_801B98E4();
    printf("%s::Finalize\n", lbl_8053B948[kind - 1].m_gadget.name);
}

TVehicleBase *TVehicleCar::Create(int kind) {
    return new TVehicleCar(kind);
}

bool TVehicleCar::fn_801B6234() {
    return true;
}

} // namespace Vehicle
