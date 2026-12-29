/* Vehicle::TVehicleCarMove, the object that moves a car (class name from the type names of the
 * shared pointer that Vehicle::TVehicleCar keeps it in; the file name is inferred from it).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first,
 * as in Game/fn_8026EE9C.cpp). */
/* Matching workaround: the unit's .rodata starts with the type names that TNumEdit.h and
 * CharaColliBaseCharInfo.h produce through their stand-in inline functions (see TNumEdit.h). The
 * headers come first, in the order of what they put in the unit's .rodata: the TNumEdit names,
 * the axes (USA (GUPE8P) 0x804CE3C4), the zero templates of ToRwV3d.h (0x804CE3E8), then the
 * CharaColliBase names, as in HintRing.cpp. Revisit when the original inline functions, their real
 * callers or the header with the conversion are recovered. */
/* Not matching, in the data: the original's .rodata, .data and .sdata end with the type names, type
 * records and tables of Sonicteam::Gindows::Utility::VariableEditor::VariableBasic<float>,
 * Sonicteam::Gindows::Object, Sonicteam::Gindows::Utility::VariableEditor::Variable and
 * boost::bad_function_call (USA (GUPE8P) .rodata 0x804CE738-0x804CE840, .data
 * 0x8053BE84-0x8053BF10, .sdata 0x805E85F0-0x805E8610), whose code is not in the game: this file
 * does not produce them. The tables of the shared-pointer counters and exceptions before them hold
 * zeros in the game where this build has the entries, as for other files' copies the linker did not
 * keep. */
#include "Game/TNumEdit.h"
#include "Game/FrameRotationAxes.h"
#include "Game/ToRwV3d.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/TVehicleCarMove.h"
#include "Game/AdjustAngle.h"
#include "Game/CharaColliBase.h"
#include "Game/MetersToUnits.h"
#include "Game/CollisionEffect.h"
#include "Game/CharCommonCommand.h"
#include "Game/PlayerCommand.h"
#include "Game/SharedConstants.h"
#include "Game/TVehicleCamera.h"
#include "Game/TVehicleCar.h"
#include "Game/GameState.h"
#include "Game/StageActionManager.h"
#include "Game/TBlockManage.h"
#include "Game/GamePeripheral.h"
#include "Game/AudioManager.h"
#include "Game/CollisionManager.h"
#include "Game/CharaColliManager.h"
#include "Game/SphereTriangle.h"
#include "Game/VariableEditor.h"
#include "Game/VehicleAttack.h"
#include "Game/VehicleEffect.h"
#include "Game/ClumpUtility.h"
#include "Game/MotionBinding.h"
#include "Game/fn_801BFC28.h"
#include "Game/MotionControl.h"
#include "Game/VehicleResource.h"
#include "Game/SoundId.h"
#include "rw/rpworld.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include <cmath>
#include <cstdint>
#include <cstring>

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using Sonicteam::System::Peripheral::PadState;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

namespace Vehicle {

/* The movement parameters of one car kind (placeholder name and field names; the four records, one
 * per kind, are indexed by TVehicleCarMove::m_carType). */
struct UnkCarMoveParam_8053BAF0 {
    /* The car kind's name. */
    /* 0x00 */ const char *name;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ float field_0x18;
    /* 0x1C */ float field_0x1C;
    /* 0x20 */ float field_0x20;
    /* 0x24 */ float field_0x24;
    /* 0x28 */ float field_0x28;
    /* 0x2C */ float field_0x2C;
    /* 0x30 */ float field_0x30;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38;
    /* 0x3C */ float field_0x3C;
    /* 0x40 */ float field_0x40;
    /* 0x44 */ float field_0x44;
    /* 0x48 */ float field_0x48;
    /* 0x4C */ float field_0x4C;
    /* 0x50 */ float field_0x50;
    /* 0x54 */ float field_0x54;
    /* 0x58 */ float field_0x58;
    /* 0x5C */ float field_0x5C;
    /* 0x60 */ float field_0x60;
    /* 0x64 */ float field_0x64;
    /* 0x68 */ float field_0x68;
    /* 0x6C */ float field_0x6C;
    /* 0x70 */ float field_0x70;
    /* 0x74 */ float field_0x74;
    /* 0x78 */ float field_0x78;
    /* 0x7C */ float field_0x7C;
    /* 0x80 */ const Vector3 *field_0x80;
    /* 0x84 */ const Vector3 *field_0x84;
    /* 0x88 */ const Vector3 *field_0x88;
    /* 0x8C */ float field_0x8C;
    /* 0x90 */ float field_0x90;
    /* 0x94 */ float field_0x94;
    /* 0x98 */ float field_0x98;
    /* 0x9C */ float field_0x9C;
    /* 0xA0 */ float field_0xA0;
    /* The steepest ground, as an angle in radians: fn_801B9B18 compares a wheel's ground vector
     * with the body's up vector against its cosine. */
    /* 0xA4 */ float m_maxSlope;
    /* 0xA8 */ float field_0xA8;
};
CHECK_SIZEOF(UnkCarMoveParam_8053BAF0, 0xAC);

/* What the car's queries pass to IsVehicleObstacle (name inferred): VehicleFilterParam of
 * Game/fn_801BFB70.cpp with the vehicle added. The constructor and the destructor are the implicit
 * ones (USA (GUPE8P) 0x801B9ADC and 0x801B9A80). */
struct CarFilterParam {
    /* 0x00 */ u32 mask;
    /* 0x04 */ boost::shared_ptr<CharaColliBase> ignored1; /* TVehicleBase::GetRideColli */
    /* 0x0C */ boost::shared_ptr<CharaColliBase> ignored2; /* TVehicleBase::GetHitColli */
    /* The vehicle that tests (name inferred): fn_801B9CA8 stores its vehicle argument here and
     * fn_801B995C stores 0. IsVehicleObstacle does not read it. */
    /* 0x14 */ TVehicleBase *vehicle;
};
CHECK_SIZEOF(CarFilterParam, 0x18);

/* The filter of the car's queries (name inferred): everything that has one of the flags in mask is
 * an obstacle, except the car's own two collision objects. */
static bool IsVehicleObstacle(const CollisionFilterRecord *record);
static bool fn_801B9CA8(TVehicleBase *vehicle, u32 mask, Vector3 *position, Vector3 *movement,
                        float radius, bool slide, boost::weak_ptr<CharInfo> *hitOwner, int maxHits,
                        BitSet32 *flags, Vector3 *ground, Vector3 *hitPoint);

/* Matching workaround: stands for a class that this file includes. Which one is unknown. The
 * file's .bss also holds the stage action manager's static object and the record of its destructor,
 * and the record lies in front of the vectors below (USA (GUPE8P) 0x80581074), although no function
 * here calls the manager's accessor. A file gets both when a member function defined in a class
 * calls the accessor, even if that function is never used (UnkSoundManagerUser.h is the same case,
 * and Singleton.h says why the linker keeps these copies). The class and its method are inferred.
 * Revisit when the header is found. */
class UnkStageActionManagerUser {
  public:
    static StageActionManager *GetStageActionManager() {
        return StageActionManager::Instance();
    }
};

/* The three vectors of each car kind's parameter record (placeholder names). */
static Vector3 s_vector_80581080(0.0f, 16.0f, 0.0f);
static Vector3 s_vector_8058108C(6.0f, 5.0f, 15.0f);
static Vector3 s_vector_80581098(0.0f, 2.0f, 65.0f);
static Vector3 s_vector_805810A4(0.0f, 16.0f, 0.0f);
static Vector3 s_vector_805810B0(6.0f, 5.0f, 15.0f);
static Vector3 s_vector_805810BC(0.0f, 2.0f, 60.0f);
static Vector3 s_vector_805810C8(0.0f, 18.0f, 0.0f);
static Vector3 s_vector_805810D4(8.0f, 8.0f, 22.0f);
static Vector3 s_vector_805810E0(0.0f, 10.0f, 75.0f);
static Vector3 s_vector_805810EC(0.0f, 16.0f, 0.0f);
static Vector3 s_vector_805810F8(3.0f, 5.0f, 15.0f);
static Vector3 s_vector_80581104(0.0f, 2.0f, 45.0f);

// clang-format off
/* The parameter records of the four car kinds (placeholder name). */
static UnkCarMoveParam_8053BAF0 s_params[4] = {
    {"Jeep", 6, 70, 3.0f, 24.0f, -0.1f, 450.0f, 180.0f, 360.0f, 180.0f, 1.0f, 1.5f, 9.0f,
     -127.0f, -9.0f, -0.1f, 3.0f, 14.0f, 0.97f, 0.011f, 2.6f, 1.0f, 1.52f, 360.0f, 1.3f, 150.0f,
     0.2f, 60.0f, 1.0f, 0.03f, 0.075f, 1.75f, &s_vector_80581080, &s_vector_8058108C,
     &s_vector_80581098, 13.0f, 12.0f, 9.5f, -1.5f, -0.0003f, 0.1f,
     45.0f * (g_pi / 180.0f), 0.007f},
    {"Open", 6, 50, 2.4f, 19.2f, -0.1f, 600.0f, 180.0f, 450.0f, 225.0f, 1.0f, 1.5f, 9.0f,
     -127.0f, -9.0f, -0.1f, 3.0f, 14.0f, 0.97f, 0.011f, 2.6f, 1.0f, 1.3f, 360.0f, 1.3f, 180.0f,
     0.2f, 60.0f, 1.0f, 0.03f, 0.075f, 1.75f, &s_vector_805810A4, &s_vector_805810B0,
     &s_vector_805810BC, 13.0f, 12.0f, 9.5f, -1.5f, -0.0003f, 0.1f,
     45.0f * (g_pi / 180.0f), 0.007f},
    {"GUN", 10, 200, 3.0f, 24.0f, -0.1f, 450.0f, 135.0f, 230.0f, 115.0f, 1.0f, 1.5f, 9.0f,
     -127.0f, -9.0f, -0.1f, 3.0f, 14.0f, 0.97f, 0.011f, 2.6f, 1.0f, 1.52f, 360.0f, 1.3f, 200.0f,
     0.2f, 60.0f, 1.0f, 0.03f, 0.075f, 1.75f, &s_vector_805810C8, &s_vector_805810D4,
     &s_vector_805810E0, 20.0f, 12.0f, 10.5f, -1.5f, -0.0003f, 0.1f,
     45.0f * (g_pi / 180.0f), 0.007f},
    {"BIKE", 4, 40, 1.5f, 14.0f, -0.1f, 700.0f, 150.0f, 350.0f, 200.0f, 1.0f, 1.3f, 9.0f,
     -127.0f, -9.0f, -0.1f, 3.0f, 14.0f, 0.97f, 0.011f, 2.6f, 1.0f, 1.52f, 12.0f, 0.3f, 150.0f,
     0.2f, 60.0f, 0.5f, 0.04f, 0.1f, 1.75f, &s_vector_805810EC, &s_vector_805810F8,
     &s_vector_80581104, 13.0f, 8.0f, 5.5f, 7.0f, 0.0f, 0.6f, 60.0f * (g_pi / 180.0f),
     0.01f},
};
// clang-format on

/* Writable floats of the file (.sdata, USA (GUPE8P) 0x805E8578-0x805E85B8; meanings unknown). */
static float lbl_805E8578 = 0.006667f;
static float lbl_805E857C = 1.5f;
static float lbl_805E8580 = 0.8f;
static float lbl_805E8584 = 0.1f;
static float lbl_805E8588 = 0.25f;
static float lbl_805E858C = 25.0f;
static float lbl_805E8590 = 1.5f;
static float lbl_805E8594 = 0.1f;
static float lbl_805E8598 = 0.5f;
static float lbl_805E859C = 8.0f;
static float lbl_805E85A0 = 18.0f;
static float lbl_805E85A4 = 6.0f;
static float lbl_805E85A8 = 18.0f;
static float lbl_805E85AC = 6.0f;
static float lbl_805E85B0 = 18.0f;
static float lbl_805E85B4 = 6.0f;

void TVehicleCarMove::fn_801BF7C0(Kind::Id kind) {}

TVehicleCarMove::TVehicleCarMove(TVehicleCar *car, CarType type) : m_carType(type), m_car(car) {
    memset(m_bodies, 0, sizeof(m_bodies));
    memset(&field_0x23C, 0, sizeof(field_0x23C));
    field_0x2A4 = 0;
    field_0x2A0 = 0;
    //! @bug The first driving update can read a previous car's pending driver motion.
    //! A leftover 5 starts the damage motion. Zero means no pending motion.
#ifndef SHADOW_MATCHING
    field_0x29C = 0;
#endif
}

TVehicleCarMove::~TVehicleCarMove() {
    fn_801BF4E8();
}

void TVehicleCarMove::fn_801BF52C() {
    fn_801BEE58(1, 0);
    fn_801BAA4C();
    fn_801BC284();
    fn_801BABF8(0, 0);
    //! @bug The block check can read the last corner contact before any probe hits.
    //! Portable builds use the car's starting position until the first contact.
#ifndef SHADOW_MATCHING
    field_0x2A8.field_0x10 = m_bodies[0].m_position;
#endif
}

inline void TVehicleCarMove::StopAttack() {
    m_vehicleAttack->ClearDamageCallback();
    m_vehicleAttack->ReleaseCollision();
}

void TVehicleCarMove::fn_801BF4E8() {
    StopAttack();
    delete m_vehicleAttack;
}

void TVehicleCarMove::fn_801BEE58(int state, int arg) {
    if (state == m_bodies[0].field_0x0) {
        return;
    }

    switch (state) {
    case 1:
        field_0x268.reset();
        break;
    case 2: {
        GamePeripheral *object = GamePeripheralSingleton::Instance();
        field_0x260 = object->m_userPads[arg];
        field_0x268 = boost::shared_ptr<TVehicleCamera>(new TVehicleCamera(
            &field_0x2A8.field_0x0, &m_bodies[0].m_rotation, s_params[m_carType].field_0x88));
        if (m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
            field_0x29C = 6;
        }
        const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
        fn_801BA854(0x200, CULLING_GROUP_PLAYER, 1.25f, 1.25f, param->field_0x7C);
        m_vehicleAttack->SetCollision(field_0x278);
        m_vehicleAttack->SetDamageCallback(boost::bind(&TVehicleCarMove::OnDamage, this, _1));
        m_vehicleAttack->SetHitCallbacks(boost::bind(&TVehicleCarMove::OnHitBefore, this, _1),
                                         boost::bind(&TVehicleCarMove::OnHitAfter, this, _1));
        field_0x2A8.field_0xD = 1;
        break;
    }
    case 3:
        field_0x268.reset();
        break;
    }
    m_bodies[0].field_0x0 = state;
}

void TVehicleCarMove::fn_801BE8B0(float dt) {
    if (g_gameState.currentStage.IsStopped()) {
        return;
    }

    if (m_bodies[0].field_0x0 == 1 && field_0x2A8.field_0xE == 0 &&
        m_bodies[0].m_wheels[1].field_0x30 >= 0.1f) {
        boost::shared_ptr<TBlockManage::forBlockCheck> blockCheck(
            TBlockManage::CreateBlockCheck(&field_0x2A8.field_0x10));
        if (TBlockManage::IsCheckLoading(blockCheck)) {
            return;
        }
    }

    fn_801BB3A8();
    switch (m_bodies[0].field_0x0) {
    case 1:
        memset(&m_bodies[0].field_0x54, 0, sizeof(m_bodies[0].field_0x54));
        fn_801BC90C(dt);
        fn_801BB834(dt);
        fn_801BB3F0(dt);
        fn_801BC484(dt);
        fn_801BDA84();
        break;
    case 2:
        fn_801BD800(dt);
        fn_801BC90C(dt);
        fn_801BB834(dt);
        fn_801BB3F0(dt);
        fn_801C067C(m_car, m_car->GetHitColli());
        fn_801BC484(dt);
        fn_801BDA84();
        break;
    }
    fn_801BB01C();
    if (m_bodies[0].field_0x0 == 2) {
        fn_801BC3F8();
    }

    if (m_car->GetHealth() <= 0.0f) {
        AudioManager::Instance()->Play(SE_WV46_CARCRASH, 0, 0);
        if (m_car->m_vehicleEffect != 0) {
            Matrix34 matrix = Matrix34::Translation(m_bodies[0].m_position);
            matrix.RotateZ(m_bodies[0].m_rotation.z);
            matrix.RotateX(m_bodies[0].m_rotation.x);
            matrix.RotateY(m_bodies[0].m_rotation.y);
            /* m_vehicleEffect always holds the Vehicle::Effect task (see TVehicleBase). */
            static_cast<Effect *>(m_car->m_vehicleEffect)->PlayDestroyedEffect(&matrix);
        }
        m_car->MakeDriverJump(0);
        m_car->Finish();
    }
    field_0x0++;
}

/* Sets the frames of the car's models from the movement state (behaviour inferred): the common
 * models, the models of the damage level in use and the four tires. Then it stores the position and
 * rotation that the car gives as its own (field_0x284, the position from part 8's frame) and the
 * position that the camera follows (field_0x2A8). */
void TVehicleCarMove::fn_801BDFA8() {
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    int i;

    RwMatrix *bodyMatrix = RwMatrixCreate();
    RwV3d position = ToRwV3d(body->m_position);
    RwMatrixTranslate(bodyMatrix, &position, rwCOMBINEREPLACE);
    RotateZ(bodyMatrix, rwCOMBINEPRECONCAT, body->m_rotation.z);
    RotateX(bodyMatrix, rwCOMBINEPRECONCAT, body->m_rotation.x);
    RotateY(bodyMatrix, rwCOMBINEPRECONCAT, body->m_rotation.y);
    if (m_carType == CAR_TYPE_BIKE) {
        RotateZ(bodyMatrix, rwCOMBINEPRECONCAT, body->field_0x48);
    }

    RwMatrix *partMatrix = RwMatrixCreate();
    RwV3d pivot = ToRwV3d(body->field_0x8C.field_0x10);
    RwV3d lift = {0.0f, body->field_0x4C, 0.0f};
    RotateX(partMatrix, rwCOMBINEREPLACE, -body->field_0x6C.field_0xC);
    RotateZ(partMatrix, rwCOMBINEPOSTCONCAT, body->field_0x48);
    RotateX(partMatrix, rwCOMBINEPOSTCONCAT, body->field_0x44);
    RwMatrixTranslate(partMatrix, &lift, rwCOMBINEPOSTCONCAT);
    RotateY(partMatrix, rwCOMBINEPOSTCONCAT, body->field_0x8C.field_0x1C.y);
    RotateX(partMatrix, rwCOMBINEPOSTCONCAT, body->field_0x8C.field_0x1C.x);
    RotateZ(partMatrix, rwCOMBINEPOSTCONCAT, body->field_0x8C.field_0x1C.z);
    RwMatrixTranslate(partMatrix, &pivot, rwCOMBINEPOSTCONCAT);

    for (i = 0; i < CAR_COMMON_MODEL_COUNT; i++) {
        if (m_car->m_models.m_commonModels[i].m_clump != 0) {
            fn_801BC224(m_car->m_models.m_commonModels[i].m_clump);
            RwFrame *frame =
                static_cast<RwFrame *>(m_car->m_models.m_commonModels[i].m_clump->object.parent);
            if (i == CAR_COMMON_MODEL_TIRES) {
                RwFrameTransform(frame, bodyMatrix, rwCOMBINEREPLACE);
            } else if (i == CAR_COMMON_MODEL_HEADLIGHT && m_carType == CAR_TYPE_BIKE) {
                /* The original takes this frame from the clump again: the North American Xbox
                 * release loads it a second time here (0x243179). */
                RwFrame *attachedFrame = static_cast<RwFrame *>(
                    m_car->m_models.m_commonModels[i].m_clump->object.parent);
                RwMatrix *attachPoint = RwFrameGetLTM(GetPartFrame(CAR_PART_HANDLEBAR));
                RwFrameTransform(attachedFrame, attachPoint, rwCOMBINEREPLACE);
            } else {
                RwFrameTransform(frame, partMatrix, rwCOMBINEREPLACE);
            }
        }
    }

    if (body->m_damageLevel != m_bodies[1].m_damageLevel) {
        m_car->ReleaseDamageModels(m_bodies[1].m_damageLevel);
        m_car->LoadDamageModels(body->m_damageLevel);
        SetBrakeLights(body->field_0x54.field_0x8);
        /* The two sounds are swapped. The PS2 release (SLUS-21261, 0x40B41C and 0x40B44C) and the
         * North American Xbox release (0x243208 and 0x243221) swap them too. */
        if (m_carType == CAR_TYPE_BIKE) {
            AudioManager::Instance()->Play(SE_WV46_CARCRASH, 0, 0);
        } else {
            AudioManager::Instance()->Play(SE_WV60_BIKECRASH, 0, 0);
        }
    }

    for (i = 0; i < CAR_DAMAGE_MODEL_COUNT; i++) {
        CarDamageLevel level = body->m_damageLevel;
        if (m_car->m_models.m_damageModels[level][i].m_clump != 0) {
            fn_801BC224(m_car->m_models.m_damageModels[level][i].m_clump);
            if (m_car->m_models.m_damageModels[level][i].m_motion != 0) {
                Vector3 partPosition;
                Vector3 partRotation;
                partPosition.x = body->field_0x8C.field_0x10.x;
                partPosition.y = body->field_0x8C.field_0x10.y;
                partPosition.z = body->field_0x8C.field_0x10.z;
                Angle3 angles;
                Matrix34 matrix = Matrix34::RotationZ(body->field_0x8C.field_0x1C.z);
                matrix.RotateX(body->field_0x8C.field_0x1C.x);
                matrix.RotateY(body->field_0x8C.field_0x1C.y);
                matrix.Translate(Vector3(0.0f, body->field_0x4C, 0.0f));
                matrix.RotateX(body->field_0x44);
                matrix.RotateZ(body->field_0x48);
                matrix.RotateX(-body->field_0x6C.field_0xC);
                GetRotZXY(&angles, &matrix);
                partRotation.x = angles.x;
                partRotation.y = angles.y;
                partRotation.z = angles.z;
                stMtnSetPositionAndRotation(m_car->m_models.m_damageModels[level][i].m_motion,
                                            &partPosition, &partRotation, 1);
                stMtnRequestCurrentFrame(m_car->m_models.m_damageModels[level][i].m_motion, 0,
                                         body->field_0x3C);
                stMtnUpdatePlayWork(m_car->m_models.m_damageModels[level][i].m_motion);
                m_car->m_models.m_damageModels[level][i].m_motionBinding->Update();
            } else {
                RwFrameTransform(
                    static_cast<RwFrame *>(m_car->m_models.m_damageModels[body->m_damageLevel][i]
                                               .m_clump->object.parent),
                    partMatrix, rwCOMBINEREPLACE);
            }
        }
    }

    if (body->field_0x54.field_0x8 != m_bodies[1].field_0x54.field_0x8) {
        SetBrakeLights(body->field_0x54.field_0x8);
    }

    for (int wheel = 0; wheel < 4; wheel++) {
        switch (wheel) {
        case 0: {
            RwFrame *frame = GetPartFrame(CAR_PART_FRONT_LEFT_TIRE);
            if (frame != 0) {
                RwV3d position = frame->modelling.pos;
                RwFrameRotate(frame, &s_xAxis, body->field_0x8C.field_0x0[wheel] * (180.0f / g_pi),
                              rwCOMBINEREPLACE);
                RwFrameRotate(frame, &s_yAxis, field_0x23C.field_0x4 * (180.0f / g_pi),
                              rwCOMBINEPOSTCONCAT);
                RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
            }
            break;
        }
        case 1: {
            RwFrame *frame = GetPartFrame(CAR_PART_FRONT_RIGHT_TIRE);
            if (frame != 0) {
                RwV3d position = frame->modelling.pos;
                RwFrameRotate(frame, &s_xAxis, body->field_0x8C.field_0x0[wheel] * (180.0f / g_pi),
                              rwCOMBINEREPLACE);
                RwFrameRotate(frame, &s_yAxis, field_0x23C.field_0x4 * (180.0f / g_pi),
                              rwCOMBINEPOSTCONCAT);
                RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
            }
            break;
        }
        case 2: {
            RwFrame *frame = GetPartFrame(CAR_PART_REAR_LEFT_TIRE);
            if (frame != 0) {
                RwV3d position = frame->modelling.pos;
                RwFrameRotate(frame, &s_xAxis, body->field_0x8C.field_0x0[wheel] * (180.0f / g_pi),
                              rwCOMBINEREPLACE);
                RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
            }
            break;
        }
        case 3: {
            RwFrame *frame = GetPartFrame(CAR_PART_REAR_RIGHT_TIRE);
            if (frame != 0) {
                RwV3d position = frame->modelling.pos;
                RwFrameRotate(frame, &s_xAxis, body->field_0x8C.field_0x0[wheel] * (180.0f / g_pi),
                              rwCOMBINEREPLACE);
                RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
            }
            break;
        }
        }
    }

    RwMatrixDestroy(bodyMatrix);
    RwMatrixDestroy(partMatrix);

    RwFrame *originFrame = GetPartFrame(CAR_PART_SEAT);
    if (originFrame != 0) {
        RwMatrix *ltm = RwFrameGetLTM(originFrame);
        field_0x284.m_position.x = ltm->pos.x;
        field_0x284.m_position.y = ltm->pos.y;
        field_0x284.m_position.z = ltm->pos.z;
    }

    Matrix34 matrix = Matrix34::RotationZ(body->field_0x8C.field_0x1C.z);
    matrix.RotateX(body->field_0x8C.field_0x1C.x);
    matrix.RotateY(body->field_0x8C.field_0x1C.y);
    matrix.RotateX(body->field_0x44);
    matrix.RotateZ(body->field_0x48);
    matrix.RotateX(-body->field_0x6C.field_0xC);
    GetRotZXY(&field_0x284.m_rotation, &matrix);

    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    field_0x2A8.field_0x0.x = body->m_position.x;
    field_0x2A8.field_0x0.z = body->m_position.z;
    field_0x2A8.field_0x0.y = body->m_position.y + param->field_0x8C;
}

/* The car's command handler (behaviour inferred): SetAngleCommand sets the yaw, ClrVelocityCommand
 * zeroes the body's velocity, speed and the wheels' velocities, SetVelocityCommand sets them from
 * half its velocity and turns the body to face it; each of them marks the command as received (a
 * DamageCommand is ignored). A command that is not marked goes on to
 * TVehicleBase::ForwardCommandToDriver. The casts are tested. */
void TVehicleCarMove::fn_801BDD84(CharCommand *command) {
    switch (command->m_type) {
    case CharCommand::TYPE_SET_ANGLE: {
        SetAngleCommand *angle = dynamic_cast<SetAngleCommand *>(command);
        if (angle != 0) {
            m_bodies[0].m_rotation.y = angle->m_angles.y;
        }
        command->SetReceived();
        break;
    }
    case CharCommand::TYPE_CLR_VELOCITY:
        m_bodies[0].field_0x34 = 0.0f;
        m_bodies[0].field_0x28 = Vector3(0.0f, 0.0f, 0.0f);
        m_bodies[0].m_wheels[0].field_0xC = Vector3(0.0f, 0.0f, 0.0f);
        m_bodies[0].m_wheels[1].field_0xC = Vector3(0.0f, 0.0f, 0.0f);
        command->SetReceived();
        break;
    case CharCommand::TYPE_SET_VELOCITY: {
        SetVelocityCommand *velocity = dynamic_cast<SetVelocityCommand *>(command);
        if (velocity != 0) {
            m_bodies[0].field_0x28 = velocity->m_velocity * lbl_805E8598;
            m_bodies[0].field_0x34 = m_bodies[0].field_0x28.Length();
            m_bodies[0].m_wheels[0].field_0xC = velocity->m_velocity * lbl_805E8598;
            m_bodies[0].m_wheels[1].field_0xC = velocity->m_velocity * lbl_805E8598;

            Matrix34 matrix = Matrix34::RotationX(-m_bodies[0].m_rotation.x);
            matrix.RotateZ(-m_bodies[0].m_rotation.z);
            Vector3 local(matrix.TransformDirection(velocity->m_velocity));
            Angle3 angles;
            GetAngleXY(-local, &angles.x, &angles.y);
            m_bodies[0].m_rotation.y = angles.y;
            fn_801BA770();
        }
        command->SetReceived();
        break;
    }
    case CharCommand::TYPE_DAMAGE:
        break;
    }

    if ((command->m_flags & CharCommand::FLAG_RECEIVED) == 0) {
        m_car->ForwardCommandToDriver(command);
    }
}

/* Plays the car's looped sounds, and SE_WV48_CARBOUNCING once when field_0x23C.field_0x14 is set
 * (behaviour inferred). The owner key of a looped sound is this object's address plus the sound id
 * (USA (GUPE8P) 0x801BDAB4 adds 0x202C, SE_WV44_CARBRAKE, to this), so each car keeps its own slot
 * for an id. The sound manager only stores and compares the key (see AudioManager::Play), and the
 * sums lie past the end of the 0x2F0 byte object, so they are formed as std::uintptr_t integers and
 * never as object pointers. */
void TVehicleCarMove::fn_801BDA84() {
    if (m_bodies[0].field_0x0 == 2 && m_bodies[0].field_0x54.field_0x8) {
        AudioManager::Instance()->Play(
            SE_WV44_CARBRAKE, 0,
            reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) +
                                           SE_WV44_CARBRAKE),
            SE_OPTION_RENEW, 0, 5);
    }
    /* The original tests the float by itself: compared with 0.0f, the function differs
     * in 3 words. */
    if (m_bodies[0].field_0x6C.field_0x0 && m_bodies[0].field_0x0 == 2) {
        int volume = 80.0f * (m_bodies[0].field_0x6C.field_0x0 / 60.0f) + 47.0f;
        if (volume > 127) {
            volume = 127;
        }
        AudioManager::Instance()->Play(
            SE_WV59_BIKESLIP, 0,
            reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) +
                                           SE_WV59_BIKESLIP),
            SE_OPTION_RENEW, volume, 3);
    }
    if (field_0x23C.field_0x14 != 0) {
        AudioManager::Instance()->Play(SE_WV48_CARBOUNCING, 0, 0);
        field_0x23C.field_0x14 = 0;
    }
    if (m_bodies[0].field_0x0 == 2) {
        if (field_0x2A8.field_0xD != 0) {
            int volume = -127.0f * (std::fabs(m_bodies[0].field_0x34) / 2.0f);
            if (volume > 0) {
                volume = 0;
            }
            if (volume < -127) {
                volume = -127;
            }
            switch (m_carType) {
            case CAR_TYPE_JEEP:
                AudioManager::Instance()->Play(
                    SE_WV52_JPSTARTUP, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) +
                                                   SE_WV52_JPSTARTUP),
                    SE_OPTION_RENEW, volume, 3);
                break;
            case CAR_TYPE_OPEN:
                AudioManager::Instance()->Play(
                    SE_WV49_OPSTARTUP, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) +
                                                   SE_WV49_OPSTARTUP),
                    SE_OPTION_RENEW, volume, 3);
                break;
            case CAR_TYPE_GUN:
                AudioManager::Instance()->Play(
                    SE_WV55_ACSTARTUP, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) +
                                                   SE_WV55_ACSTARTUP),
                    SE_OPTION_RENEW, volume, 3);
                break;
            case CAR_TYPE_BIKE:
                AudioManager::Instance()->Play(
                    SE_WV63_BIKESTARTUP, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) +
                                                   SE_WV63_BIKESTARTUP),
                    SE_OPTION_RENEW, volume, 3);
                break;
            }
        }
        if (field_0x2A8.field_0xD == 0) {
            int volume = 127.0f * (std::fabs(m_bodies[0].field_0x34) / 2.0f) + -127.0f;
            if (volume > 0) {
                volume = 0;
            }
            if (volume < -127) {
                volume = -127;
            }
            switch (m_carType) {
            case CAR_TYPE_JEEP:
                AudioManager::Instance()->Play(
                    SE_WV54_JPENGINE, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) +
                                                   SE_WV54_JPENGINE),
                    SE_OPTION_RENEW, volume, 3);
                break;
            case CAR_TYPE_OPEN:
                AudioManager::Instance()->Play(
                    SE_WV51_OPENGINE, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) +
                                                   SE_WV51_OPENGINE),
                    SE_OPTION_RENEW, volume, 3);
                break;
            case CAR_TYPE_GUN:
                AudioManager::Instance()->Play(
                    SE_WV57_ACENGINE, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) +
                                                   SE_WV57_ACENGINE),
                    SE_OPTION_RENEW, volume, 3);
                break;
            case CAR_TYPE_BIKE:
                AudioManager::Instance()->Play(
                    SE_WV65_BIKENGINE, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) +
                                                   SE_WV65_BIKENGINE),
                    SE_OPTION_RENEW, volume, 3);
                break;
            }
        }
    }
}

/* Stores the pad's input in the first body's block at 0x54 (behaviour inferred): a value that
 * approaches the first stick's x, a flag for each of the other five inputs (the one at 0x5 only
 * while the speed is below lbl_805E858C), and for three of them an amount that approaches 1.0f
 * while the input is given and 0.0f while it is not. The inputs of the flags at 0x4 and 0x7 also
 * clear field_0x2A8.field_0xD. */
void TVehicleCarMove::fn_801BD800(float dt) {
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];

    float stickX = GamePeripheralSingleton::Instance()->GetStickX(field_0x260);
    body->field_0x54.field_0x0 =
        InterDivPosF(stickX, body->field_0x54.field_0x0, lbl_805E859C, 1.0f);

    if (GamePeripheralSingleton::Instance()->IsHeld(field_0x260, PadState::BUTTON_A)) {
        body->field_0x54.field_0x6 = 1;
        body->field_0x54.field_0xC =
            InterDivPosF(1.0f, body->field_0x54.field_0xC, lbl_805E85A0, 1.0f);
    } else {
        body->field_0x54.field_0x6 = 0;
        body->field_0x54.field_0xC =
            InterDivPosF(0.0f, body->field_0x54.field_0xC, lbl_805E85A4, 1.0f);
    }

    if (GamePeripheralSingleton::Instance()->IsPressed(field_0x260, PadState::BUTTON_A)) {
        body->field_0x54.field_0x4 = 1;
        if (field_0x2A8.field_0xD != 0) {
            field_0x2A8.field_0xD = 0;
        }
    } else {
        body->field_0x54.field_0x4 = 0;
    }

    if (GamePeripheralSingleton::Instance()->IsHeld(field_0x260, PadState::BUTTON_X)) {
        body->field_0x54.field_0x8 = true;
        body->field_0x54.field_0x14 =
            InterDivPosF(1.0f, body->field_0x54.field_0x14, lbl_805E85A8, 1.0f);
    } else {
        body->field_0x54.field_0x8 = false;
        body->field_0x54.field_0x14 =
            InterDivPosF(0.0f, body->field_0x54.field_0x14, lbl_805E85AC, 1.0f);
    }

    if (GamePeripheralSingleton::Instance()->GetStickY(field_0x260) > 0.45f) {
        body->field_0x54.field_0x7 = 1;
        body->field_0x54.field_0x10 =
            InterDivPosF(1.0f, body->field_0x54.field_0x10, lbl_805E85B0, 1.0f);
        if (field_0x2A8.field_0xD != 0) {
            field_0x2A8.field_0xD = 0;
        }
    } else {
        body->field_0x54.field_0x7 = 0;
        body->field_0x54.field_0x10 =
            InterDivPosF(0.0f, body->field_0x54.field_0x10, lbl_805E85B4, 1.0f);
    }

    if (GamePeripheralSingleton::Instance()->IsPressed(field_0x260, PadState::BUTTON_X) &&
        std::fabs(body->field_0x34) < lbl_805E858C) {
        body->field_0x54.field_0x5 = 1;
    } else {
        body->field_0x54.field_0x5 = 0;
    }
}

inline void TVehicleCarMove::LowerTilt(float dt) {
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    body->field_0x6C.field_0xC -= param->field_0x78 * dt;
    if (body->field_0x6C.field_0xC < 0.0f) {
        body->field_0x6C.field_0xC = 0.0f;
    }
}

inline void TVehicleCarMove::RaiseTilt(float dt) {
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    body->field_0x6C.field_0xC += param->field_0x78 * dt;
    if (body->field_0x6C.field_0xC >= param->field_0x74) {
        body->field_0x6C.field_0xC = param->field_0x74;
    }
}

/* Updates the timers at 0x0, 0x4 and 0x8 and the tilt at 0xC of the first body's object at 0x6C
 * (behaviour inferred). "Clears" below means the three timers are set to 0.0f.
 * - No wheel on the ground: clears.
 * - Timer 0x0 running (above 0): it runs on and the tilt falls. The block's byte at
 *   0x4 clears and sets field_0x2A8.field_0xC. Timer 0x8 runs while |x| of the vector at 0x14 is
 *   below param's 0x6C or the body's float at 0x34 is below lbl_805E858C; when it reaches param's
 *   0x70 it clears and sets field_0x2A8.field_0xC.
 * - Timer 0x4 at param's 0x68 or above: the tilt rises. With the float at 0x34 below
 *   param's 0x64 it clears; otherwise, when the block's byte at 0x6 is set, timer 0x0 starts while
 *   the first stick's |x| is above 0.4 and it clears when not.
 * - Otherwise the tilt falls, and timer 0x4 runs while the float at 0x34 is at param's 0x64 or
 *   above and the byte at 0x6 is clear; when not, it clears. */
void TVehicleCarMove::fn_801BD55C(float dt) {
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    if (!fn_801B9B18(body, &body->m_wheels[0]) && !fn_801B9B18(body, &body->m_wheels[1])) {
        body->field_0x6C.field_0x0 = 0.0f;
        body->field_0x6C.field_0x4 = 0.0f;
        body->field_0x6C.field_0x8 = 0.0f;
        return;
    }

    if (body->field_0x6C.field_0x0 > 0.0f) {
        body->field_0x6C.field_0x0 += dt;
        LowerTilt(dt);
        if (body->field_0x54.field_0x4 != 0) {
            body->field_0x6C.field_0x0 = 0.0f;
            body->field_0x6C.field_0x4 = 0.0f;
            body->field_0x6C.field_0x8 = 0.0f;
            field_0x2A8.field_0xC = 1;
        }
        if (std::fabs(body->field_0x6C.field_0x14.x) < param->field_0x6C ||
            body->field_0x34 < lbl_805E858C) {
            body->field_0x6C.field_0x8 += dt;
            if (body->field_0x6C.field_0x8 >= param->field_0x70) {
                body->field_0x6C.field_0x0 = 0.0f;
                body->field_0x6C.field_0x4 = 0.0f;
                body->field_0x6C.field_0x8 = 0.0f;
                field_0x2A8.field_0xC = 1;
            }
        }
    } else if (body->field_0x6C.field_0x4 >= param->field_0x68) {
        RaiseTilt(dt);
        if (body->field_0x34 >= param->field_0x64) {
            if (body->field_0x54.field_0x6 != 0) {
                if (std::fabs(GamePeripheralSingleton::Instance()->GetStickX(field_0x260)) > 0.4f) {
                    body->field_0x6C.field_0x0 += dt;
                } else {
                    body->field_0x6C.field_0x0 = 0.0f;
                    body->field_0x6C.field_0x4 = 0.0f;
                    body->field_0x6C.field_0x8 = 0.0f;
                }
            }
        } else {
            body->field_0x6C.field_0x0 = 0.0f;
            body->field_0x6C.field_0x4 = 0.0f;
            body->field_0x6C.field_0x8 = 0.0f;
        }
    } else {
        LowerTilt(dt);
        if (body->field_0x34 >= param->field_0x64 && body->field_0x54.field_0x6 == 0) {
            body->field_0x6C.field_0x4 += dt;
        } else {
            body->field_0x6C.field_0x0 = 0.0f;
            body->field_0x6C.field_0x4 = 0.0f;
            body->field_0x6C.field_0x8 = 0.0f;
        }
    }
}

Vector3 TVehicleCarMove::fn_801BD2F4(UnkCarMoveWheel_801BF774 *wheel, const Matrix34 *matrix) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    float previous = m_bodies[1].field_0x34;
    Vector3 forward(matrix->TransformDirection(Vector3(0.0f, 0.0f, -1.0f)));
    Vector3 up(matrix->TransformDirection(Vector3(0.0f, 1.0f, 0.0f)));
    Vector3 right(matrix->TransformDirection(Vector3(1.0f, 0.0f, 0.0f)));
    Vector3 push(g_zeroVector);

    if (fn_801B9B18(body, wheel)) {
        if (body->field_0x54.field_0x7 != 0 && previous < lbl_805E858C) {
            push = forward * -param->field_0x24 * body->field_0x54.field_0x10;
        }
        if (body->field_0x54.field_0x6 != 0 && previous > -lbl_805E858C &&
            previous < param->field_0x18) {
            push = forward * param->field_0x20 * body->field_0x54.field_0xC;
        }
    }

    if (fn_801B9B18(body, wheel)) {
        push += Vector3(0.0f, param->field_0x34, 0.0f);
        if (!wheel->field_0x24.Test(2) && field_0x2A8.field_0xC == 0) {
            SplitVector(0, &wheel->field_0xC, wheel->field_0xC, right);
        }
    } else {
        push += Vector3(0.0f, param->field_0x34, 0.0f);
    }
    return push;
}

void TVehicleCarMove::fn_801BD0C8(float dt, UnkCarMoveWheel_801BF774 *wheel,
                                  const Vector3 *acceleration, const Vector3 *normal) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    if (wheel->field_0x24.Test(0)) {
        if (m_bodies[0].field_0x0 == 2) {
            if (fn_801B9B18(body, wheel) && !body->field_0x54.field_0x8) {
                if (field_0x2A8.field_0xC != 0) {
                    Vector3 velocityAlong;
                    Vector3 velocityAcross;
                    SplitVector(&velocityAlong, &velocityAcross, wheel->field_0xC, *normal);
                    Vector3 accelerationAlong;
                    Vector3 accelerationAcross;
                    SplitVector(&accelerationAlong, &accelerationAcross, *acceleration, *normal);
                    IntegrateMotion(&wheel->field_0x0, &velocityAlong, &accelerationAlong,
                                    param->field_0x30, dt);
                    IntegrateMotion(&wheel->field_0x0, &velocityAcross, &accelerationAcross,
                                    param->field_0x28, dt);
                    wheel->field_0xC = velocityAlong + velocityAcross;
                } else {
                    IntegrateMotion(&wheel->field_0x0, &wheel->field_0xC, acceleration,
                                    param->field_0x28, dt);
                }
            } else {
                IntegrateMotion(&wheel->field_0x0, &wheel->field_0xC, acceleration,
                                param->field_0x30 * body->field_0x54.field_0x14 + param->field_0x2C,
                                dt);
            }
        } else {
            IntegrateMotion(&wheel->field_0x0, &wheel->field_0xC, acceleration,
                            5.0f * param->field_0x30, dt);
        }
    } else {
        Vector3 velocityAcross;
        Vector3 velocityAlong;
        SplitVector(&velocityAlong, &velocityAcross, wheel->field_0xC, Vector3(0.0f, -1.0f, 0.0f));
        Vector3 accelerationAcross;
        Vector3 accelerationAlong;
        SplitVector(&accelerationAlong, &accelerationAcross, *acceleration,
                    Vector3(0.0f, -1.0f, 0.0f));
        IntegrateMotion(&wheel->field_0x0, &velocityAcross, &accelerationAcross, 3.75f, dt);
        IntegrateMotion(&wheel->field_0x0, &velocityAlong, &accelerationAlong, 0.6667f, dt);
        wheel->field_0xC = velocityAcross + velocityAlong;
    }
}

void TVehicleCarMove::fn_801BCEF4(float dt, UnkCarMoveWheel_801BF774 *wheel,
                                  const Vector3 *acceleration, const Vector3 *normal) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    if (wheel->field_0x24.Test(0)) {
        if (fn_801B9B18(body, wheel) && !body->field_0x54.field_0x8) {
            Vector3 velocityAlong;
            Vector3 velocityAcross;
            SplitVector(&velocityAlong, &velocityAcross, wheel->field_0xC, *normal);
            Vector3 accelerationAlong;
            Vector3 accelerationAcross;
            SplitVector(&accelerationAlong, &accelerationAcross, *acceleration, *normal);
            IntegrateMotion(&wheel->field_0x0, &velocityAlong, &accelerationAlong,
                            param->field_0x2C, dt);
            IntegrateMotion(&wheel->field_0x0, &velocityAcross, &accelerationAcross,
                            param->field_0x28, dt);
            wheel->field_0xC = velocityAlong + velocityAcross;
        } else {
            IntegrateMotion(&wheel->field_0x0, &wheel->field_0xC, acceleration,
                            param->field_0x30 * body->field_0x54.field_0x14 + param->field_0x2C,
                            dt);
        }
    } else {
        Vector3 velocityAcross;
        Vector3 velocityAlong;
        SplitVector(&velocityAlong, &velocityAcross, wheel->field_0xC, Vector3(0.0f, -1.0f, 0.0f));
        Vector3 accelerationAcross;
        Vector3 accelerationAlong;
        SplitVector(&accelerationAlong, &accelerationAcross, *acceleration,
                    Vector3(0.0f, -1.0f, 0.0f));
        IntegrateMotion(&wheel->field_0x0, &velocityAcross, &accelerationAcross, 3.75f, dt);
        IntegrateMotion(&wheel->field_0x0, &velocityAlong, &accelerationAlong, 0.6667f, dt);
        wheel->field_0xC = velocityAcross + velocityAlong;
    }
}

float TVehicleCarMove::fn_801BCE58() {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    float speed = std::fabs(m_bodies[0].field_0x34);
    if (speed < param->field_0x1C) {
        float t = speed / param->field_0x1C;
        return 0.033333f *
               (-m_bodies[0].field_0x54.field_0x0 *
                ((1.0f - t) * (param->field_0x10 - param->field_0xC) + param->field_0xC));
    }
    return 0.033333f * (-m_bodies[0].field_0x54.field_0x0 * param->field_0xC);
}

/* The drive step for one frame (behaviour inferred). It takes the body's forward, up and side
 * axes from its rotation, runs the input step fn_801BD55C and stores the velocity in the body's
 * own frame at field_0x6C.field_0x14. Then:
 * - while the previous body's value at field_0x6C.field_0x0 is positive, it turns the yaw by the
 *   steering (field_0x54.field_0x0, scaled by the parameters at 0xC, 0x58 and 0xA8 and by dt),
 *   stores fn_801BCE58's angle and steps both wheels with fn_801BCEF4 under forward * parameter
 *   0x5C * field_0x54.field_0xC + up * parameter 0x34 when field_0x54's byte 6 is set, or under no
 *   acceleration;
 * - otherwise it clears field_0x2A8's flag at 0xC once the sideways speed is below 0.1, takes
 *   each wheel's push from fn_801BD2F4 (the front wheel's in the frame turned by fn_801BCE58's
 *   angle), adds the push of the wheel on the ground to the other one's when only one is on the
 *   ground (fn_801B9B18), and steps the wheels with fn_801BD0C8.
 * In both cases it then updates the speed (negative when moving backwards) and, in state 2 unless
 * field_0x29C is 5, sets field_0x29C: 4 or 3 by the sign of the sideways velocity in the first
 * case; 2 below a speed of -60, 1 above a quarter of the parameter at 0x18 and 6 otherwise in the
 * second. It copies the velocity and the speed to field_0x23C. */
void TVehicleCarMove::fn_801BC90C(float dt) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];

    if (body->field_0x54.field_0x5 != 0) {
        fn_801BA5A8();
    }

    Matrix34 rotation = Matrix34::RotationZ(body->m_rotation.z);
    rotation.RotateX(body->m_rotation.x);
    rotation.RotateY(body->m_rotation.y);
    Vector3 forward = rotation.TransformDirection(Vector3(0.0f, 0.0f, -1.0f));
    Vector3 up = rotation.TransformDirection(Vector3(0.0f, 1.0f, 0.0f));
    Vector3 side = rotation.TransformDirection(Vector3(1.0f, 0.0f, 0.0f));
    fn_801BD55C(dt);

    Matrix34 inverse = Matrix34::RotationY(-body->m_rotation.y);
    inverse.RotateX(-body->m_rotation.x);
    inverse.RotateZ(-body->m_rotation.z);
    body->field_0x6C.field_0x14 = inverse.TransformDirection(body->field_0x28);

    if (m_bodies[1].field_0x6C.field_0x0 > 0.0f) {
        Vector3 acceleration(g_zeroVector);
        float turn = -body->field_0x54.field_0x0 * param->field_0xC * param->field_0x58 * dt *
                     param->field_0xA8;
        body->m_rotation.y += turn;
        fn_801BA770();
        field_0x23C.field_0x4 = fn_801BCE58();
        if (body->field_0x54.field_0x6 != 0) {
            acceleration =
                forward * param->field_0x5C * body->field_0x54.field_0xC + up * param->field_0x34;
        }
        fn_801BCEF4(dt, &body->m_wheels[0], &acceleration, &side);
        fn_801BCEF4(dt, &body->m_wheels[1], &acceleration, &side);
        body->field_0x34 = body->field_0x28.Length();
        if (Dot(body->field_0x28, forward) < 0.0f) {
            body->field_0x34 *= -1.0f;
        }
        if (body->field_0x6C.field_0x14.x > 0.0f) {
            if (m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
                field_0x29C = 4;
            }
        } else {
            if (m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
                field_0x29C = 3;
            }
        }
        field_0x23C.field_0x8 = body->field_0x28;
        field_0x23C.field_0x0 = body->field_0x34;
    } else {
        if (field_0x2A8.field_0xC != 0 && std::fabs(body->field_0x6C.field_0x14.x) < 0.1f) {
            field_0x2A8.field_0xC = 0;
        }
        Vector3 pushes[2];
        pushes[1] = fn_801BD2F4(&body->m_wheels[1], &rotation);
        /* The result is not used, as in the original (USA (GUPE8P) 0x801BCC60). */
        std::fabs(body->field_0x34);
        float steering = fn_801BCE58();
        field_0x23C.field_0x4 = steering;
        Matrix34 steered = rotation * Matrix34::RotationY(steering);
        pushes[0] = fn_801BD2F4(&body->m_wheels[0], &steered);
        if (!fn_801B9B18(body, &body->m_wheels[1]) && fn_801B9B18(body, &body->m_wheels[0])) {
            pushes[1] += pushes[0];
        } else if (!fn_801B9B18(body, &body->m_wheels[0]) &&
                   fn_801B9B18(body, &body->m_wheels[1])) {
            pushes[0] += pushes[1];
        }
        fn_801BD0C8(dt, &body->m_wheels[0], &pushes[0], &side);
        fn_801BD0C8(dt, &body->m_wheels[1], &pushes[1], &side);
        body->field_0x34 = body->field_0x28.Length();
        if (Dot(body->field_0x28, forward) < 0.0f) {
            body->field_0x34 *= -1.0f;
        }
        if (body->field_0x34 < -60.0f) {
            if (m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
                field_0x29C = 2;
            }
        } else if (body->field_0x34 > param->field_0x18 / 4.0f) {
            if (m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
                field_0x29C = 1;
            }
        } else {
            if (m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
                field_0x29C = 6;
            }
        }
        field_0x23C.field_0x8 = body->field_0x28;
        field_0x23C.field_0x0 = body->field_0x34;
    }
}

/* The animation step for one frame (behaviour inferred). It turns the four parts' angles
 * (field_0x8C.field_0x0) by the speed times dt times the parameter at 0x14. For a damage level
 * other than 0, it advances the body's motion frame (field_0x3C) once for each of the level's three
 * models that has a motion with a positive end frame, by the speed divided by the parameter at
 * 0x18, times the parameter at 0x54, and wraps it to that motion's start frame at its end. It
 * counts the timer at field_0x2A4 down and clears field_0x2A0 when it runs out. In state 2, with
 * the timer out and a new value in field_0x29C, it sends the driver a
 * Player::SetExternalMotionCommand with the car's motions for slot field_0x29C - 1 (values 1 to 6;
 * for value 5 it also restarts the timer at 60), then records the value in field_0x2A0 and clears
 * field_0x29C. Without a driver nothing is sent and the timer is not restarted, but the value is
 * still recorded and cleared.
 *
 * Unchecked contracts: m_car must be valid, the damage level in range and the parameter at 0x18 not
 * zero. */
void TVehicleCarMove::fn_801BC484(float dt) {
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];

    for (int i = 0; i < 4; i++) {
        body->field_0x8C.field_0x0[i] += param->field_0x14 * (field_0x23C.field_0x0 * dt);
    }

    if (body->m_damageLevel != CAR_DAMAGE_0) {
        for (int i = 0; i < CAR_DAMAGE_MODEL_COUNT; i++) {
            if (m_car->m_models.m_damageModels[body->m_damageLevel][i].m_motion != 0) {
                MotionRange range;
                stMtnGetRange(m_car->m_models.m_damageModels[body->m_damageLevel][i].m_motion, 0,
                              &range);
                if (range.endFrame > 0.0f) {
                    body->field_0x3C +=
                        param->field_0x54 * (field_0x23C.field_0x0 / param->field_0x18);
                    if (body->field_0x3C >= range.endFrame) {
                        body->field_0x3C = range.startFrame;
                    }
                }
            }
        }
    }

    if (field_0x2A4 != 0) {
        field_0x2A4--;
        if (field_0x2A4 == 0) {
            field_0x2A0 = 0;
        }
    }

    if (m_bodies[0].field_0x0 == 2 && field_0x2A4 == 0 && field_0x29C != field_0x2A0) {
        boost::shared_ptr<CharInfo> driver = m_car->GetDriver().lock();
        switch (field_0x29C) {
        case 1:
            if (driver) {
                driver->ReceiveCommand(new Player::SetExternalMotionCommand(
                    *CarDriverMotionsSingleton::Instance()->Get(m_carType,
                                                                CAR_DRIVER_MOTION_CRUISE),
                    0.0f, 4));
            }
            break;
        case 2:
            if (driver) {
                driver->ReceiveCommand(new Player::SetExternalMotionCommand(
                    *CarDriverMotionsSingleton::Instance()->Get(m_carType,
                                                                CAR_DRIVER_MOTION_CRUISE_BACK),
                    0.0f, 4));
            }
            break;
        case 3:
            if (driver) {
                driver->ReceiveCommand(new Player::SetExternalMotionCommand(
                    *CarDriverMotionsSingleton::Instance()->Get(m_carType,
                                                                CAR_DRIVER_MOTION_CRUISE_LEFT),
                    0.0f, 4));
            }
            break;
        case 4:
            if (driver) {
                driver->ReceiveCommand(new Player::SetExternalMotionCommand(
                    *CarDriverMotionsSingleton::Instance()->Get(m_carType,
                                                                CAR_DRIVER_MOTION_CRUISE_RIGHT),
                    0.0f, 4));
            }
            break;
        case 5:
            if (driver) {
                field_0x2A4 = 60;
                driver->ReceiveCommand(new Player::SetExternalMotionCommand(
                    *CarDriverMotionsSingleton::Instance()->Get(m_carType,
                                                                CAR_DRIVER_MOTION_DAMAGE),
                    0.0f, 4));
            }
            break;
        case 6:
            if (driver) {
                driver->ReceiveCommand(new Player::SetExternalMotionCommand(
                    *CarDriverMotionsSingleton::Instance()->Get(m_carType, CAR_DRIVER_MOTION_IDLE),
                    0.0f, 4));
            }
            break;
        }
        field_0x2A0 = field_0x29C;
        field_0x29C = 0;
    }
}

void TVehicleCarMove::fn_801BC3F8() {
    Line segment;
    segment.start = m_bodies[1].m_position;
    segment.end = m_bodies[0].m_position;
    if (fn_801BFB70(segment)) {
        StopAttack();
        fn_801BA854(0x203, CULLING_GROUP_TRIGGER, 1.0f, 1.0f, 1.0f);
        m_car->KillDriver();
    }
}

void TVehicleCarMove::fn_801BC284() {
    for (int i = 0; i <= 3; i++) {
        field_0x2C4[i] = boost::shared_ptr<CollisionEffect>(new CollisionEffect);
    }
}

void TVehicleCarMove::fn_801BC224(RpClump *clump) {
    if (m_bodies[0].field_0x40 != m_bodies[1].field_0x40) {
        if (m_bodies[0].field_0x40 & 1) {
            objRpClumpForAllAtomicsToHide(clump);
        } else {
            objRpClumpForAllAtomicsToRender(clump);
            SetBrakeLights(m_bodies[0].field_0x54.field_0x8);
        }
    }
}

void TVehicleCarMove::fn_801BC0E0(float dt, UnkCarMoveWheel_801BF774 *wheel, Vector3 *position) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    Vector3 movement = wheel->field_0x0 - *position;
    if (fn_801B9B18(&m_bodies[0], wheel)) {
        float along = Dot(movement, wheel->field_0x18);
        movement -= wheel->field_0x18 * along;
        movement += wheel->field_0x18 * param->field_0x38 * dt;
    } else {
        movement.y += param->field_0x38 * dt;
    }

    Vector3 hitPoint;
    fn_801B9BAC(&hitPoint, &wheel->field_0x18, m_car, position, &movement, &wheel->field_0x24,
                param->field_0x90, 0);
    if (movement.Length() != 0.0f) {
        SplitVector(&wheel->field_0xC, 0, wheel->field_0xC, movement.Normalized());
    }
}

/* Clips motion so that sphere, moved by it, stops where it touches other, then moves sphere by the
 * clipped motion (behaviour inferred; see SweepSpherePoint). */
void TVehicleCarMove::fn_801BBFB0(Sphere *sphere, Vector3 *motion, const Sphere *other) {
    float radius = sphere->radius + other->radius;
    Vector3 offset(sphere->center - other->center);
    RwV3d collisionMotion = ToRwV3d(*motion);
    RwV3d collisionOffset = ToRwV3d(offset);
    SweepSpherePoint(&collisionOffset, radius, &collisionMotion, 0);
    *motion = ToVector3(&collisionMotion);
    sphere->center += *motion;
}

/* The body's step for one frame (behaviour inferred). It sweeps the wheel in the direction of
 * travel (the front one when the speed is positive) from its previous position towards its target
 * (fn_801BC0E0), clips the other wheel's move against it (fn_801BBFB0) and sweeps that one too. The
 * line between the two wheels gives the yaw and pitch, and the ground normals of the wheels on the
 * ground (fn_801B9B18), or the body's up vector when neither is, give the roll, which is eased back
 * to level in the air. From these it rebuilds the rotation, the up vector, the position (the
 * wheels' midpoint raised by the parameter at 0x90 along the up vector) and, for a step longer than
 * 0, the velocity, the speed (negative when moving backwards) and the wheels' velocities. It then
 * eases the parts' angles (0x8C) towards the body's, leans the body into the turn, updates each
 * wheel's time in the air and sets field_0x23C's flag on landing after at least lbl_805E8588
 * seconds. While that flag is set and neither wheel is on the ground, it passes -5 to the car's
 * AddHealth (as the damage callback OnDamage passes the negated damage), restarts the body's timer
 * at 0x40 at 60, plays SE_WV47_CARDAMAGED and keeps the health from falling below 0. The pitch that
 * GetAngleXZ returns is not used. */
void TVehicleCarMove::fn_801BB834(float dt) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    UnkCarMoveBody_801BF70C *previous = &m_bodies[1];

    if (body->field_0x40 != 0) {
        body->field_0x40--;
    }

    float radius;
    if (param->field_0x90 > param->field_0x94) {
        radius = param->field_0x94 - lbl_805E8594;
    } else {
        radius = param->field_0x90;
    }

    Vector3 wheelPositions[2];
    if (body->field_0x34 > 0.0f) {
        wheelPositions[0] = previous->m_wheels[0].field_0x0;
        fn_801BC0E0(dt, &body->m_wheels[0], &wheelPositions[0]);
        Sphere frontSphere(&wheelPositions[0], radius);
        Sphere rearSphere(&previous->m_wheels[1].field_0x0, radius);
        Vector3 motion = body->m_wheels[1].field_0x0 - previous->m_wheels[1].field_0x0;
        fn_801BBFB0(&rearSphere, &motion, &frontSphere);
        body->m_wheels[1].field_0x0 = rearSphere.center;
        wheelPositions[1] = previous->m_wheels[1].field_0x0;
        fn_801BC0E0(dt, &body->m_wheels[1], &wheelPositions[1]);
    } else {
        wheelPositions[1] = previous->m_wheels[1].field_0x0;
        fn_801BC0E0(dt, &body->m_wheels[1], &wheelPositions[1]);
        Sphere rearSphere(&wheelPositions[1], radius);
        Sphere frontSphere(&previous->m_wheels[0].field_0x0, radius);
        Vector3 motion = body->m_wheels[0].field_0x0 - previous->m_wheels[0].field_0x0;
        fn_801BBFB0(&frontSphere, &motion, &rearSphere);
        body->m_wheels[0].field_0x0 = frontSphere.center;
        wheelPositions[0] = previous->m_wheels[0].field_0x0;
        fn_801BC0E0(dt, &body->m_wheels[0], &wheelPositions[0]);
    }

    Angle3 angles;
    Vector3 axis = wheelPositions[0] - wheelPositions[1];
    GetAngleXY(-axis, &angles.x, &angles.y);

    Vector3 up(g_zeroVector);
    if (fn_801B9B18(body, &body->m_wheels[0]) || fn_801B9B18(body, &body->m_wheels[1])) {
        if (fn_801B9B18(body, &body->m_wheels[0])) {
            up += body->m_wheels[0].field_0x18;
        } else if (fn_801B9B18(body, &body->m_wheels[1])) {
            up += body->m_wheels[1].field_0x18;
        }
        up.Normalize();
    } else {
        up = body->field_0x1C;
    }

    Matrix34 inverse = Matrix34::RotationX(-angles.x);
    inverse.RotateY(-angles.y);
    up = inverse.TransformDirection(up);
    float pitch;
    GetAngleXZ(&up, &pitch, &angles.z);
    if (!fn_801B9B18(body, &body->m_wheels[0]) && !fn_801B9B18(body, &body->m_wheels[1])) {
        angles.z = InterDivAngF(0.0f, angles.z, 16.0f, 1.0f);
    }

    Matrix34 rotation = Matrix34::RotationY(angles.y);
    rotation.RotateX(angles.x);
    rotation.RotateZ(angles.z);
    GetRotYXZ(&body->m_rotation, &rotation);
    body->field_0x1C = rotation.TransformDirection(Vector3(0.0f, 1.0f, 0.0f));
    Vector3 forward = rotation.TransformDirection(Vector3(0.0f, 0.0f, -1.0f));
    body->m_position = (wheelPositions[0] + wheelPositions[1]) * 0.5f;
    body->m_position += -body->field_0x1C * param->field_0x90;
    fn_801BA770();

    if (dt != 0.0f) {
        body->field_0x28 = (body->m_position - previous->m_position) * (1.0f / dt);
        body->field_0x34 = body->field_0x28.Length();
        if (Dot(body->field_0x28, forward) < 0.0f) {
            body->field_0x34 *= -1.0f;
        }
        body->m_wheels[0].field_0xC =
            (body->m_wheels[0].field_0xC +
             (body->m_wheels[0].field_0x0 - previous->m_wheels[0].field_0x0) * (1.0f / dt)) *
            0.5f;
        body->m_wheels[1].field_0xC =
            (body->m_wheels[1].field_0xC +
             (body->m_wheels[1].field_0x0 - previous->m_wheels[1].field_0x0) * (1.0f / dt)) *
            0.5f;
    }

    body->field_0x8C.field_0x10 = body->m_position;
    body->field_0x8C.field_0x1C.x =
        InterDivAngF(body->field_0x8C.field_0x1C.x, body->m_rotation.x, 2.0f, 1.0f);
    body->field_0x8C.field_0x1C.y = body->m_rotation.y;
    body->field_0x8C.field_0x1C.z =
        InterDivAngF(body->field_0x8C.field_0x1C.z, body->m_rotation.z, 2.0f, 1.0f);

    float turn = AngleDifference(body->m_rotation.y, previous->m_rotation.y);
    float lean = param->field_0x98 * turn;
    if (previous->field_0x6C.field_0x0 > 0.0f) {
        float extra = body->field_0x6C.field_0x14.x * param->field_0x9C;
        lean += extra;
    }
    if (lean < -param->field_0xA0) {
        lean = -param->field_0xA0;
    } else if (lean > param->field_0xA0) {
        lean = param->field_0xA0;
    }
    body->field_0x48 = InterDivAngF(lean, body->field_0x48, 16.0f, 1.0f);

    for (int i = 0; i <= 1; i++) {
        if (body->m_wheels[i].field_0x24.Test(0)) {
            if (body->m_wheels[i].field_0x30 >= lbl_805E8588) {
                field_0x23C.field_0x14 = 1;
                body->m_wheels[i].field_0x28 = previous->m_wheels[i].field_0xC.y * lbl_805E8578;
                if (body->m_wheels[i].field_0x28 < -lbl_805E857C) {
                    body->m_wheels[i].field_0x28 = -lbl_805E857C;
                }
            }
            body->m_wheels[i].field_0x30 = 0.0f;
        } else {
            body->m_wheels[i].field_0x30 += dt;
        }
    }

    if (field_0x23C.field_0x14 != 0 && !fn_801B9B18(body, &body->m_wheels[0]) &&
        !fn_801B9B18(body, &body->m_wheels[1])) {
        m_car->AddHealth(-5.0f);
        body->field_0x40 = 60;
        AudioManager::Instance()->Play(SE_WV47_CARDAMAGED, 0, 0);
        if (m_car->GetHealth() < 0.0f) {
            m_car->SetHealth(0.0f);
        }
    }
}

/* The step of the car's suspension (behaviour inferred): each wheel's value at 0x28 swings back to
 * 0 as a damped spring, with its last value at 0x2C. Their mean and the pitch between the two
 * wheels go to the body's values at 0x4C and 0x44. */
void TVehicleCarMove::fn_801BB750() {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    for (int i = 0; i < 2; i++) {
        float velocity = body->m_wheels[i].field_0x28 - body->m_wheels[i].field_0x2C;
        float next = velocity * lbl_805E8580 + -body->m_wheels[i].field_0x28 * lbl_805E8584;
        body->m_wheels[i].field_0x2C = body->m_wheels[i].field_0x28;
        body->m_wheels[i].field_0x28 = next;
    }
    body->field_0x4C = 0.5f * (body->m_wheels[0].field_0x28 + body->m_wheels[1].field_0x28);

    Vector3 direction(0.0f, body->m_wheels[0].field_0x28 - body->m_wheels[1].field_0x28,
                      2.0f * -param->field_0x94);
    Angle3 angles;
    GetAngleXY(direction, &angles.x, &angles.y);
    body->field_0x44 = angles.x;
}

int TVehicleCarMove::fn_801BB698() const {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    int damage = 0;
    if (m_bodies[0].field_0x0 == 2) {
        damage = param->field_0x4 * (2.0f * std::fabs(m_bodies[0].field_0x34)) / param->field_0x18;
        if (std::fabs(m_bodies[0].field_0x34) > 0.2f * lbl_805E858C) {
            damage++;
        }
    }
    return damage;
}

void TVehicleCarMove::OnDamage(AttackCallbackParam &param) {
    if (m_bodies[0].field_0x40 == 0) {
        m_car->AddHealth(-param.m_damage);
        if (m_car->GetHealth() > 0.0f) {
            param.m_result = ATTACK_RESULT_DAMAGED;
            AudioManager::Instance()->Play(SE_WV47_CARDAMAGED, 0, 0);
        } else {
            param.m_result = ATTACK_RESULT_DESTROYED;
            m_car->SetHealth(0.0f);
        }
        m_bodies[0].field_0x40 = 60;
    } else {
        param.m_result = ATTACK_RESULT_BLOCKED;
    }
}

void TVehicleCarMove::OnHitBefore(AttackCallbackParam &param) {
    if (!param.m_defender.expired()) {
        if (m_hitList.Contains(param.m_defender)) {
            param.m_isCancelled = true;
        }
        m_hitList.Add(param.m_defender);
        if (param.m_isCancelled) {
            return;
        }
    }
    field_0x23C.field_0x18 = fn_801BB698();
    param.m_damage = field_0x23C.field_0x18;
}

void TVehicleCarMove::OnHitAfter(AttackCallbackParam &param) {
    field_0x23C.field_0x1C = 1;
    switch (param.m_result) {
    case ATTACK_RESULT_DAMAGED:
        m_car->AddHealth(-field_0x23C.field_0x18);
        if (m_car->GetHealth() < 0.0f) {
            m_car->SetHealth(0.0f);
        }
        field_0x23C.field_0x1C = 0;
        break;
    default:
        field_0x23C.field_0x1C = 1;
        break;
    }
}

void TVehicleCarMove::fn_801BB3F0(float dt) {
    fn_801BB750();
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    if (body->m_wheels[0].field_0x24.Test(0) && body->m_wheels[1].field_0x24.Test(0) &&
        !fn_801B9B18(body, &body->m_wheels[0]) && !fn_801B9B18(body, &body->m_wheels[1])) {
        body->field_0x50 += dt;
        if (body->field_0x50 >= lbl_805E8590) {
            m_car->SetHealth(0.0f);
        }
    }
}

void TVehicleCarMove::fn_801BB3A8() {
    m_bodies[1] = m_bodies[0];
    m_hitList.Decrement(1);
    m_hitList.RemoveExpired();
}

/* The end-of-update step (behaviour inferred). For the first two updates (field_0x0 below 2) it
 * clears the body's velocity. In state 2 unless field_0x29C is 5, it sets field_0x29C to 5 when the
 * speed has dropped by more than 100 since the previous body. It takes the damage level from the
 * car's health in thirds of the parameter at 0x8 (CarDamageLevel). Then it probes one corner per
 * frame, chosen by the frame counter of g_gameState: the four corners at the parameter's vector at
 * 0x84 with x and z mirrored, or for the bike the two points at x 0 with z mirrored. It places the
 * corner the vector's y below the body, probes from the corner raised back along the body's up
 * vector to one unit below it (fn_801B995C) and records the result in field_0x2A8. The corner's
 * collision effect, if there is one, plays at the hit point when there was a hit and the speed is
 * above lbl_805E858C; otherwise it is stopped (CollisionEffect::Stop).
 *
 * Unchecked contracts: m_car must be valid and the parameter at 0x8 not zero. The health is
 * truncated to whole thirds; a health below minus a third of the parameter at 0x8 would give a
 * level above CAR_DAMAGE_2, which fn_801BC484 uses as an index (this file only stores values from 0
 * to the maximum: SetHealth with 0 or the maximum, AddHealth, which clamps). */
void TVehicleCarMove::fn_801BB01C() {
    if (field_0x0 < 2) {
        m_bodies[0].field_0x28 = Vector3(0.0f, 0.0f, 0.0f);
    }
    if (std::fabs(m_bodies[1].field_0x34) - std::fabs(m_bodies[0].field_0x34) > 100.0f &&
        m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
        field_0x29C = 5;
    }

    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    int thirds = m_car->GetHealth() / param->field_0x8 / (1.0f / 3.0f);
    if (thirds >= 3) {
        thirds = 2;
    }
    m_bodies[0].m_damageLevel = static_cast<CarDamageLevel>(CAR_DAMAGE_2 - thirds);

    int slot;
    Vector3 offset;
    if (m_carType == CAR_TYPE_BIKE) {
        slot = g_gameState.clock.stageFrameCount & 1;
        switch (slot) {
        case 0:
            offset.x = 0.0f;
            offset.y = -param->field_0x84->y;
            offset.z = -param->field_0x84->z;
            break;
        case 1:
            offset.x = 0.0f;
            offset.y = -param->field_0x84->y;
            offset.z = param->field_0x84->z;
            break;
        }
    } else {
        slot = g_gameState.clock.stageFrameCount & 3;
        switch (slot) {
        case 0:
            offset.x = -param->field_0x84->x;
            offset.y = -param->field_0x84->y;
            offset.z = -param->field_0x84->z;
            break;
        case 1:
            offset.x = param->field_0x84->x;
            offset.y = -param->field_0x84->y;
            offset.z = -param->field_0x84->z;
            break;
        case 2:
            offset.x = -param->field_0x84->x;
            offset.y = -param->field_0x84->y;
            offset.z = param->field_0x84->z;
            break;
        case 3:
            offset.x = param->field_0x84->x;
            offset.y = -param->field_0x84->y;
            offset.z = param->field_0x84->z;
            break;
        }
    }

    Matrix34 matrix = Matrix34::Translation(m_bodies[0].m_position);
    matrix.RotateZ(m_bodies[0].m_rotation.z);
    matrix.RotateX(m_bodies[0].m_rotation.x);
    matrix.RotateY(m_bodies[0].m_rotation.y);
    Vector3 point = matrix * offset;
    Line segment(point + m_bodies[0].field_0x1C * param->field_0x84->y,
                 point - Vector3(0.0f, 1.0f, 0.0f));
    /* fn_801B995C writes kind whenever it returns true (see its declaration). */
    u32 kind;
    field_0x2A8.field_0xE = fn_801B995C(segment, &field_0x2A8.field_0x10, &kind);
    if (field_0x2C4[slot]) {
        if (field_0x2A8.field_0xE && std::fabs(m_bodies[0].field_0x34) > lbl_805E858C) {
            field_0x2C4[slot]->PlayContinuous(&field_0x2A8.field_0x10, &m_bodies[0].field_0x1C, 0,
                                              kind);
        } else {
            field_0x2C4[slot]->Stop();
        }
    }
}

void TVehicleCarMove::fn_801BABF8(const Vector3 *position, const Angle3 *rotation) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    if (position != 0) {
        m_bodies[0].m_position = *position;
        m_bodies[0].field_0x8C.field_0x10 = *position;
    }
    if (rotation != 0) {
        m_bodies[0].m_rotation.x = rotation->x;
        m_bodies[0].m_rotation.y = rotation->y;
        m_bodies[0].m_rotation.z = rotation->z;
        m_bodies[0].field_0x8C.field_0x1C.x = rotation->x;
        m_bodies[0].field_0x8C.field_0x1C.y = rotation->y;
        m_bodies[0].field_0x8C.field_0x1C.z = rotation->z;
    }

    m_bodies[0].m_damageLevel = CAR_DAMAGE_0;
    m_bodies[0].field_0x34 = 0.0f;
    m_bodies[0].field_0x28 = g_zeroVector;
    m_bodies[0].field_0x1C.x = 0.0f;
    m_bodies[0].field_0x1C.y = 1.0f;
    m_bodies[0].field_0x1C.z = 0.0f;
    m_bodies[0].field_0x48 = 0.0f;
    m_bodies[0].field_0x44 = 0.0f;
    m_bodies[0].field_0x50 = 0.0f;
    for (int i = 0; i <= 1; i++) {
        m_bodies[0].m_wheels[i].field_0x18 = Vector3(0.0f, 1.0f, 0.0f);
        m_bodies[0].m_wheels[i].field_0xC = g_zeroVector;
        m_bodies[0].m_wheels[i].field_0x28 = 0.0f;
        m_bodies[0].m_wheels[i].field_0x2C = 0.0f;
        m_bodies[0].m_wheels[i].field_0x30 = 0.0f;
        m_bodies[0].m_wheels[i].field_0x24.Clear();
    }
    m_bodies[1] = m_bodies[0];

    fn_801BA770();
    SetBrakeLights(false);
    field_0x0 = 0;
    m_car->SetMaxHealth(param->field_0x8);
    m_car->SetHealth(param->field_0x8);
    field_0x2A8.field_0xE = 0;
    field_0x2A8.field_0xC = 0;
}

void TVehicleCarMove::fn_801BAA4C() {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    boost::weak_ptr<CharInfo> owner(boost::static_pointer_cast<CharInfo>(m_car->GetSelf().lock()));
    Vector3 size(*param->field_0x84);
    Vector3 center;
    center.x = center.z = 0.0f;
    center.y = size.y;
    size.x *= param->field_0x7C;
    size.z *= param->field_0x7C;
    field_0x270 = CharaColliManagerSingleton::Instance()->CreateBox(
        owner, size, 0, CULLING_GROUP_PLAYER, 0, center, g_zeroRotation, ROTATE_ORDER_XYZ);
    m_car->SetRideColli(field_0x270);
    m_vehicleAttack = new Attack;
    m_vehicleAttack->SetVehicle(m_car);
    fn_801BA854(0x203, CULLING_GROUP_TRIGGER, 1.0f, 1.0f, 1.0f);
}

void TVehicleCarMove::fn_801BA854(int flags, int group, float scaleX, float scaleY, float scaleZ) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    boost::weak_ptr<CharInfo> owner(boost::static_pointer_cast<CharInfo>(m_car->GetSelf().lock()));
    Vector3 size(*param->field_0x84);
    Vector3 center;
    center.x = center.z = 0.0f;
    center.y = param->field_0x84->y;
    size.x *= scaleX;
    size.y *= scaleY;
    size.z *= scaleZ;
    field_0x278 = CharaColliManagerSingleton::Instance()->CreateBox(
        owner, size, flags, group, 0, center, g_zeroRotation, ROTATE_ORDER_XYZ);
    m_car->SetHitColli(field_0x278);
}

void TVehicleCarMove::fn_801BA770() {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];
    Matrix34 matrix = Matrix34::Translation(m_bodies[0].m_position);
    matrix.RotateZ(m_bodies[0].m_rotation.z);
    matrix.RotateX(m_bodies[0].m_rotation.x);
    matrix.RotateY(m_bodies[0].m_rotation.y);
    m_bodies[0].m_wheels[0].field_0x0 =
        matrix * Vector3(0.0f, param->field_0x90, -param->field_0x94);
    m_bodies[0].m_wheels[1].field_0x0 =
        matrix * Vector3(0.0f, param->field_0x90, param->field_0x94);
}

inline RpClump *TVehicleCarMove::GetPartClump(CarPart part) const {
    const VehicleCarKindData &data = g_vehicleCarKindData[m_carType];
    if (data.m_parts[part].m_isCommon) {
        return m_car->m_models.m_commonModels[data.m_parts[part].m_model].m_clump;
    }
    return m_car->m_models.m_damageModels[m_bodies[0].m_damageLevel][data.m_parts[part].m_model]
        .m_clump;
}

RwFrame *TVehicleCarMove::GetPartFrame(CarPart part) const {
    const VehicleCarKindData &data = g_vehicleCarKindData[m_carType];
    RpClump *clump = GetPartClump(part);
    if (clump != 0) {
        return nRenderWare::SearchFrameFromFrameID(
            reinterpret_cast<RwFrame *>(clump->object.parent), data.m_parts[part].m_frame);
    }
    return 0;
}

void TVehicleCarMove::SetBrakeLights(bool on) const {
    RpClump *clump = GetPartClump(CAR_PART_BRAKE_LIGHTS);
    if (clump != 0) {
        RwFrame *frame = GetPartFrame(CAR_PART_BRAKE_LIGHTS);
        if (frame != 0) {
            if (on) {
                objRpClumpForTheAtomicsToRender(clump, frame, 0);
            } else {
                objRpClumpForTheAtomicsToHide(clump, frame, 0);
            }
        }
    }
}

void TVehicleCarMove::fn_801BA5A8() {
    m_car->MakeDriverJump(0);
    fn_801BEE58(1, 0);
    StopAttack();
    fn_801BA854(0x203, CULLING_GROUP_TRIGGER, 1.0f, 1.0f, 1.0f);
}

CarType TVehicleCarMove::GetCarType(Kind::Id kind) {
    switch (kind) {
    case Kind::NormalCar:
        return CAR_TYPE_JEEP;
    case Kind::OpenCar:
        return CAR_TYPE_OPEN;
    case Kind::ArmedCar:
        return CAR_TYPE_GUN;
    case Kind::Bike:
        return CAR_TYPE_BIKE;
    }
    return CAR_TYPE_JEEP;
}

/* Matching workaround: stands in for a function that the linker removed. It registered at least one
 * float with the debug editor, because the type names of VariableBasic<float> and its bases, their
 * lists of base classes and the space of its virtual table are in this file (USA (GUPE8P)
 * 0x804CE738, 0x8053BE84, 0x8053BEA4). It stood between fn_801BABF8 and fn_801B9CA8, because the
 * constant 0.1f lies between the constants of these two (0x805F5A8C). The value, its name and its
 * limits are unknown. The variable floats at the start of this file are likely candidates. The E3
 * 2005 prototype (G9SJ8P) has the names at the same place (0x8042D004) and no such function either.
 * Revisit if a build that keeps it turns up. */
void UnkDeadStripped_801BA558(Sonicteam::Gindows::Utility::VariableEditor::VariableGroup *group,
                              const char *name, float *value, float minimum, float maximum) {
    using namespace Sonicteam::Gindows::Utility::VariableEditor;
    group->Add(new VariableBasic<float>(name, value, minimum, maximum, 0.1f));
}

static bool IsVehicleObstacle(const CollisionFilterRecord *record) {
    const CarFilterParam *param = reinterpret_cast<const CarFilterParam *>(record->context);
    u32 mask = param->mask;

    if (record->target != 0) {
        if (record->target == param->ignored2.get()) {
            return false;
        }
        if (record->target == param->ignored1.get()) {
            return false;
        }
        if (record->flags & 0x200000) {
            return false;
        }
    }
    return (record->flags & mask) != 0;
}

/* How far each hit pushes the sphere out along the hit's normal (name inferred, as in
 * Game/fn_801BFB70.cpp). */
static const float s_hitSeparation = MetersToUnits(0.002f);

/* The car's version of the vehicles' sphere sweep fn_801BFFD8 (Game/fn_801BFB70.cpp; behaviour
 * inferred, as there): it moves a sphere of the given radius from position along movement, pass
 * after pass, and handles each hit of a pass as that function does, with these differences:
 * - a hit on a box whose object is a CharaColliBaseCharInfo of a live WEIGHT gadget (ID_WEIGHT)
 *   with an attack collider (GetAttack) is skipped, after vehicle->SetHealth(0.0f);
 * - when ground is not null, a hit whose normal has dot products of at least 0.5 with (0, 1, 0) and
 *   with *ground (within 60 degrees of both, for unit vectors) adds that normal to a sum and stores
 *   the hit point in *hitPoint when hitPoint is not null; any other hit marks the sweep as steep;
 * - the normal of the hit's face is not copied, and maxHits counts passes, not hits;
 * - at the end it sets flag 0 when a hit counted as ground, and then stores the sum, normalised, in
 *   *ground; it sets flag 2 when the sweep was steep. It clears neither flag (fn_801B9BAC does).
 * It stores the sphere's final centre in position and returns whether any pass hit something.
 *
 * Unchecked contracts: position, movement and flags must be valid; ground, hitPoint and hitOwner
 * may be null. vehicle is tested before GetRideColli, GetHitColli and OnCollision but not before
 * SetHealth, so a skipped hit with a null vehicle would call it through a null pointer; the only
 * caller, fn_801B9BAC, passes the car's vehicle. As in fn_801BFFD8, the cast of a live hit object
 * to CharaColliBaseCharInfo in the owner lookup is not tested. */
static bool fn_801B9CA8(TVehicleBase *vehicle, u32 mask, Vector3 *position, Vector3 *movement,
                        float radius, bool slide, boost::weak_ptr<CharInfo> *hitOwner, int maxHits,
                        BitSet32 *flags, Vector3 *ground, Vector3 *hitPoint) {
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    CollisionResultList *hits;
    CollisionResultList *previousHits = 0;
    Sphere sphere(position, radius);
    Vector3 motion(*movement);
    Vector3 groundSum(g_zeroVector);
    bool groundFound = false;
    bool steep = false;
    CarFilterParam filterParam;

    filterParam.mask = mask;
    filterParam.vehicle = vehicle;
    if (vehicle != 0) {
        filterParam.ignored1 = vehicle->GetRideColli();
        filterParam.ignored2 = vehicle->GetHitColli();
    }

    bool hit = false;
    bool again;
    do {
        again = false;
        Vector3 start(motion);

        hits = collisionManager->FindHitsAlongMotion(
            &sphere, &motion, COLLISION_QUERY_ALL, CULLING_GROUP_1, previousHits, IsVehicleObstacle,
            reinterpret_cast<std::intptr_t>(&filterParam), false);
        sphere.center += motion;
        if (hitOwner != 0) {
            hitOwner->reset();
        }

        if (hits != 0) {
            hit = true;
            Vector3 remaining = start - motion;
            Vector3 push(0.0f, 0.0f, 0.0f);
            float pushCount = 0.0f;

            for (CollisionResultIterator iterator = hits->Begin(); iterator != hits->End();
                 iterator++) {
                CollisionResult *result = *iterator;
                CollisionDetail *detail = result->GetDetail();

                if (!result->IsLandHit() && result->m_range->m_type == RANGE_BOX) {
                    boost::weak_ptr<CharaColliBase> target(result->GetTarget());
                    boost::shared_ptr<CharaColliBase> colli(target.lock());

                    if (colli) {
                        CharaColliBaseCharInfo *info =
                            dynamic_cast<CharaColliBaseCharInfo *>(colli.get());

                        if (info != 0) {
                            boost::weak_ptr<CharInfo> ownerRef(info->GetOwner());
                            boost::shared_ptr<CharInfo> owner(ownerRef.lock());

                            if (owner && owner->GetId() == CharInfo::ID_WEIGHT) {
                                boost::weak_ptr<CharaColliAttack> attackRef(info->GetAttack());
                                boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());

                                if (attack) {
                                    vehicle->SetHealth(0.0f);
                                    continue;
                                }
                            }
                        }
                    }
                }

                Vector3 normal(detail->GetNormal());

                if (ground != 0) {
                    if (Dot(normal, Vector3(0.0f, 1.0f, 0.0f)) >= 0.5f &&
                        Dot(normal, *ground) >= 0.5f) {
                        groundFound = true;
                        groundSum += normal;
                        if (hitPoint != 0) {
                            *hitPoint = detail->GetPoint();
                        }
                    } else {
                        steep = true;
                    }
                }

                float remainingAlong = Dot(normal, remaining);
                if (remainingAlong <= 0.0f) {
                    remaining -= remainingAlong * normal;
                }

                if (Dot(normal, *movement) <= 0.0f) {
                    Vector3 along;
                    Vector3 across;

                    SplitVector(&along, &across, *movement, normal);
                    if (vehicle != 0) {
                        Vehicle::CollisionEventArgs args;
                        args.result = result;
                        vehicle->OnCollision(args);
                    }
                    if (Dot(across, *movement) <= 0.0f) {
                        movement->Clear();
                    } else if (slide) {
                        float cosine = Dot(movement->Normalized(), along.Normalized());
                        float halfCosine = 0.5f * cosine;
                        Vector3 bounce = -along * (1.0f + halfCosine);

                        *movement += bounce;
                    } else {
                        *movement = across;
                    }
                }

                sphere.center += normal * s_hitSeparation;
                if (detail->GetContact() == COLLISION_CONTACT_OVERLAPPING) {
                    Vector3 offset = sphere.center - detail->GetPoint();
                    float offsetAlong = Dot(offset, normal);

                    if (offsetAlong >= 0.0f &&
                        offset.LengthSquared() < sphere.radius * sphere.radius) {
                        Vector3 depth = normal * (sphere.radius - offsetAlong);

                        sphere.center += depth;
                        push += depth;
                        pushCount += 1.0f;
                    }
                }

                boost::shared_ptr<CharaColliBase> colli = result->GetTarget().lock();
                boost::weak_ptr<CharInfo> owner;
                if (colli) {
                    boost::shared_ptr<CharaColliBaseCharInfo> info =
                        boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(colli);

                    owner = info->GetOwner();
                }
                if (hitOwner != 0) {
                    *hitOwner = owner;
                }
            }

            if (pushCount > 1.0f) {
                Vector3 excess = push * (1.0f / pushCount);

                sphere.center -= excess;
            }
            if (remaining.LengthSquared() > 0.001f) {
                again = true;
                motion = remaining;
            }
            if (previousHits != 0) {
                delete previousHits;
            }
            previousHits = hits;
            hits = 0;
        }
        maxHits--;
    } while (again && maxHits > 0);

    if (hits != 0) {
        delete hits;
    }
    if (previousHits != 0) {
        delete previousHits;
    }
    *position = sphere.center;
    if (groundFound) {
        flags->Set(0);
        if (ground != 0) {
            *ground = groundSum.Normalized();
        }
    }
    if (steep) {
        flags->Set(2);
    }
    return hit;
}

bool TVehicleCarMove::fn_801B9BAC(Vector3 *hitPoint, Vector3 *ground, TVehicleBase *vehicle,
                                  Vector3 *position, Vector3 *movement, BitSet32 *flags,
                                  float radius, const Vector3 *defaultGround) {
    boost::weak_ptr<CharInfo> hitOwner;
    flags->Reset(0);
    flags->Reset(2);
    if (defaultGround != 0) {
        *ground = *defaultGround;
    } else {
        *ground = Vector3(0.0f, 1.0f, 0.0f);
    }
    return fn_801B9CA8(vehicle, 0x1A93, position, movement, radius, flags->Test(1), &hitOwner, 5,
                       flags, ground, hitPoint);
}

bool TVehicleCarMove::fn_801B9B18(const UnkCarMoveBody_801BF70C *body,
                                  const UnkCarMoveWheel_801BF774 *wheel) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_carType];

    if (wheel->field_0x24.Test(0)) {
        float alignment = Dot(wheel->field_0x18, body->field_0x1C);
        if (alignment >= std::cos(param->m_maxSlope)) {
            return true;
        }
    }
    return false;
}

bool TVehicleCarMove::fn_801B995C(Line segment, Vector3 *point, u32 *kind) {
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    CarFilterParam filterParam;

    filterParam.mask = 0x1A93;
    filterParam.ignored1 = m_car->GetRideColli();
    filterParam.ignored2 = m_car->GetHitColli();
    filterParam.vehicle = 0;

    CollisionResult *result = collisionManager->FindNearestHit(
        &segment, COLLISION_QUERY_ALL, CULLING_GROUP_1, IsVehicleObstacle,
        reinterpret_cast<std::intptr_t>(&filterParam));
    if (result != 0) {
        if (result->GetDetail() != 0) {
            *point = result->GetDetail()->GetPoint();
            *kind = result->m_range->m_flags >> 28;
        }
        delete result;
        return true;
    }
    return false;
}

} // namespace Vehicle
