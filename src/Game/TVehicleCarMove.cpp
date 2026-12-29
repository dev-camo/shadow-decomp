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
#include "Game/VehicleCollision.h"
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

/* The movement parameters of one car type (name inferred, like the field names). Lengths are in the
 * game's units (a metre is ten of them), times in seconds and angles in radians. */
struct CarMoveParams {
    /* 0x00 */ const char *name;

    /* What the car does to an object that it hits at half of maxSpeed (GetHitDamage). */
    /* 0x04 */ int hitDamage;
    /* 0x08 */ int maxHealth;

    /* Thirty times the angle of the front tires at full steering: from steeringFastSpeed on, and at
     * rest. GetSteeringAngle interpolates between the two. */
    /* 0x0C */ float steeringFast;
    /* 0x10 */ float steeringSlow;
    /* The angle that the tires turn by for each unit of the way. */
    /* 0x14 */ float tireSpin;
    /* The accelerator has no effect from this speed on. */
    /* 0x18 */ float maxSpeed;
    /* 0x1C */ float steeringFastSpeed;
    /* 0x20 */ float acceleration;
    /* 0x24 */ float reverseAcceleration;

    /* The drag that IntegrateMotion takes: along the way, across it in a drift, and with the brake
     * held (on top of driftDrag). A car that slides after a drift has brakeDrag across the way. */
    /* 0x28 */ float forwardDrag;
    /* 0x2C */ float driftDrag;
    /* 0x30 */ float brakeDrag;
    /* 0x34 */ float gravity;
    /* The speed with which MoveWheel presses a wheel to the ground. */
    /* 0x38 */ float downSpeed;

    /* Not read. */
    /* 0x3C */ float field_0x3C;
    /* 0x40 */ float field_0x40;
    /* 0x44 */ float field_0x44;
    /* 0x48 */ float field_0x48;
    /* 0x4C */ float field_0x4C;
    /* 0x50 */ float field_0x50;

    /* How many frames the motions of the damaged models advance in an update at maxSpeed. */
    /* 0x54 */ float bodyMotionSpeed;

    /* The drift (UpdateDrift and UpdateDrive). driftSteering scales the turn, together with
     * steeringFast and driftTurnRate. */
    /* 0x58 */ float driftSteering;
    /* 0x5C */ float driftAcceleration;
    /* 0x60 */ float field_0x60; /* not read */
    /* A drift can begin at this speed, after the accelerator has been released for
     * driftCoastTime. */
    /* 0x64 */ float driftSpeed;
    /* 0x68 */ float driftCoastTime;
    /* It ends when the accelerator is pressed anew, or when CarDrift::m_recoverTime reaches
     * driftRecoverTime. That time grows while the sideways speed is below driftSideSpeed or the
     * speed below s_slowSpeed. */
    /* 0x6C */ float driftSideSpeed;
    /* 0x70 */ float driftRecoverTime;
    /* The largest CarDrift::m_tilt, and how fast it changes. */
    /* 0x74 */ float driftTilt;
    /* 0x78 */ float driftTiltSpeed;

    /* Scales the length of the collision boxes of a driven car, and the width and length of the
     * ride box. */
    /* 0x7C */ float boxScale;
    /* 0x80 */ const Vector3 *field_0x80; /* not read */
    /* Half the body's size: that of its collision boxes, and the place of its corners. */
    /* 0x84 */ const Vector3 *bodyHalfExtents;
    /* The camera's place and the height of the point that it follows (TVehicleCamera). */
    /* 0x88 */ const Vector3 *cameraOffset;
    /* 0x8C */ float cameraHeight;

    /* The two spheres that stand for the wheels: their radius, and their distance from the
     * middle. */
    /* 0x90 */ float wheelRadius;
    /* 0x94 */ float halfWheelbase;

    /* How far the models lean to the side: for the turn of an update, for the sideways speed of a
     * drift, and at most. */
    /* 0x98 */ float leanPerTurn;
    /* 0x9C */ float leanPerSideSpeed;
    /* 0xA0 */ float maxLean;

    /* The steepest ground that a wheel can stand on, seen from the body's up vector
     * (IsWheelOnGround). */
    /* 0xA4 */ float maxSlope;
    /* 0xA8 */ float driftTurnRate;
};
CHECK_SIZEOF(CarMoveParams, 0xAC);

/* What the car's queries pass to IsVehicleObstacle (name inferred): VehicleFilterParam of
 * Game/VehicleCollision.cpp with the vehicle added. The constructor and the destructor are the
 * implicit ones (USA (GUPE8P) 0x801B9ADC and 0x801B9A80). */
struct CarFilterParam {
    /* 0x00 */ u32 mask;
    /* 0x04 */ boost::shared_ptr<CharaColliBase> ignored1; /* TVehicleBase::GetRideColli */
    /* 0x0C */ boost::shared_ptr<CharaColliBase> ignored2; /* TVehicleBase::GetHitColli */
    /* The vehicle that tests (name inferred): SweepSphere stores its vehicle argument here and
     * FindGround stores 0. IsVehicleObstacle does not read it. */
    /* 0x14 */ TVehicleBase *vehicle;
};
CHECK_SIZEOF(CarFilterParam, 0x18);

/* The filter of the car's queries (name inferred): everything that has one of the flags in mask is
 * an obstacle, except the car's own two collision objects. */
static bool IsVehicleObstacle(const CollisionFilterRecord *record);
static bool SweepSphere(TVehicleBase *vehicle, u32 mask, Vector3 *position, Vector3 *movement,
                        float radius, bool bounces, boost::weak_ptr<CharInfo> *hitOwner,
                        int maxHits, BitSet32 *flags, Vector3 *ground, Vector3 *hitPoint);

/* The three vectors of each car type's parameter record (names inferred). */
static Vector3 s_jeepField0x80(0.0f, 16.0f, 0.0f);
static Vector3 s_jeepHalfExtents(6.0f, 5.0f, 15.0f);
static Vector3 s_jeepCameraOffset(0.0f, 2.0f, 65.0f);
static Vector3 s_openField0x80(0.0f, 16.0f, 0.0f);
static Vector3 s_openHalfExtents(6.0f, 5.0f, 15.0f);
static Vector3 s_openCameraOffset(0.0f, 2.0f, 60.0f);
static Vector3 s_gunField0x80(0.0f, 18.0f, 0.0f);
static Vector3 s_gunHalfExtents(8.0f, 8.0f, 22.0f);
static Vector3 s_gunCameraOffset(0.0f, 10.0f, 75.0f);
static Vector3 s_bikeField0x80(0.0f, 16.0f, 0.0f);
static Vector3 s_bikeHalfExtents(3.0f, 5.0f, 15.0f);
static Vector3 s_bikeCameraOffset(0.0f, 2.0f, 45.0f);

// clang-format off
/* The parameter records of the four car types (name inferred). */
static CarMoveParams s_params[4] = {
    {"Jeep", 6, 70, 3.0f, 24.0f, -0.1f, 450.0f, 180.0f, 360.0f, 180.0f, 1.0f, 1.5f, 9.0f,
     -127.0f, -9.0f, -0.1f, 3.0f, 14.0f, 0.97f, 0.011f, 2.6f, 1.0f, 1.52f, 360.0f, 1.3f, 150.0f,
     0.2f, 60.0f, 1.0f, 0.03f, 0.075f, 1.75f, &s_jeepField0x80, &s_jeepHalfExtents,
     &s_jeepCameraOffset, 13.0f, 12.0f, 9.5f, -1.5f, -0.0003f, 0.1f,
     45.0f * (g_pi / 180.0f), 0.007f},
    {"Open", 6, 50, 2.4f, 19.2f, -0.1f, 600.0f, 180.0f, 450.0f, 225.0f, 1.0f, 1.5f, 9.0f,
     -127.0f, -9.0f, -0.1f, 3.0f, 14.0f, 0.97f, 0.011f, 2.6f, 1.0f, 1.3f, 360.0f, 1.3f, 180.0f,
     0.2f, 60.0f, 1.0f, 0.03f, 0.075f, 1.75f, &s_openField0x80, &s_openHalfExtents,
     &s_openCameraOffset, 13.0f, 12.0f, 9.5f, -1.5f, -0.0003f, 0.1f,
     45.0f * (g_pi / 180.0f), 0.007f},
    {"GUN", 10, 200, 3.0f, 24.0f, -0.1f, 450.0f, 135.0f, 230.0f, 115.0f, 1.0f, 1.5f, 9.0f,
     -127.0f, -9.0f, -0.1f, 3.0f, 14.0f, 0.97f, 0.011f, 2.6f, 1.0f, 1.52f, 360.0f, 1.3f, 200.0f,
     0.2f, 60.0f, 1.0f, 0.03f, 0.075f, 1.75f, &s_gunField0x80, &s_gunHalfExtents,
     &s_gunCameraOffset, 20.0f, 12.0f, 10.5f, -1.5f, -0.0003f, 0.1f,
     45.0f * (g_pi / 180.0f), 0.007f},
    {"BIKE", 4, 40, 1.5f, 14.0f, -0.1f, 700.0f, 150.0f, 350.0f, 200.0f, 1.0f, 1.3f, 9.0f,
     -127.0f, -9.0f, -0.1f, 3.0f, 14.0f, 0.97f, 0.011f, 2.6f, 1.0f, 1.52f, 12.0f, 0.3f, 150.0f,
     0.2f, 60.0f, 0.5f, 0.04f, 0.1f, 1.75f, &s_bikeField0x80, &s_bikeHalfExtents,
     &s_bikeCameraOffset, 13.0f, 8.0f, 5.5f, 7.0f, 0.0f, 0.6f, 60.0f * (g_pi / 180.0f),
     0.01f},
};
// clang-format on

/* Writable floats of the file (.sdata, USA (GUPE8P) 0x805E8578-0x805E85B8; names inferred). */

/* The suspension: how far a landing presses it for each unit of the falling speed, and at most, the
 * share of its speed that it keeps in an update, and the share of its way back that it gains. */
static float s_landingSuspension = 0.006667f;
static float s_maxSuspension = 1.5f;
static float s_suspensionDamping = 0.8f;
static float s_suspensionSpring = 0.1f;

/* A wheel lands when it has been in the air for at least this time. */
static float s_minAirTime = 0.25f;
/* Below this speed a car is slow: the driver can get off, it can drive the other way, and it raises
 * no dust. */
static float s_slowSpeed = 25.0f;
/* A car is destroyed when the updates in which it lies on its side add up to this time. */
static float s_overturnedTimeLimit = 1.5f;
/* How much smaller than half of their distance the wheels' spheres are, when their own radius is
 * larger than that. */
static float s_wheelGap = 0.1f;
/* The share of a SetVelocityCommand's velocity that the car takes over. */
static float s_velocityCommandScale = 0.5f;

/* The weights that UpdateInput gives the last value against 1 for the new one: the larger, the
 * slower the change. */
static float s_steeringWeight = 8.0f;
static float s_acceleratorPressWeight = 18.0f;
static float s_acceleratorReleaseWeight = 6.0f;
static float s_brakePressWeight = 18.0f;
static float s_brakeReleaseWeight = 6.0f;
static float s_reversePressWeight = 18.0f;
static float s_reverseReleaseWeight = 6.0f;

void TVehicleCarMove::Initialize(Kind::Id kind) {}

TVehicleCarMove::TVehicleCarMove(TVehicleCar *car, CarType type) : m_carType(type), m_car(car) {
    memset(m_bodies, 0, sizeof(m_bodies));
    memset(&m_drive, 0, sizeof(m_drive));
    m_damageMotionTimer = 0;
    m_driverMotion = CAR_DRIVER_MOTION_REQUEST_NONE;
    //! @bug The first driving update can read a previous car's pending driver motion.
    //! A leftover 5 starts the damage motion. Zero means no pending motion.
#ifndef SHADOW_MATCHING
    m_driverMotionRequest = CAR_DRIVER_MOTION_REQUEST_NONE;
#endif
}

TVehicleCarMove::~TVehicleCarMove() {
    ReleaseAttack();
}

void TVehicleCarMove::Start() {
    ChangeState(CAR_STATE_IDLE, 0);
    SetupColli();
    CreateCornerEffects();
    Reset(0, 0);
    //! @bug The block check can read the last corner contact before any probe hits.
    //! Portable builds use the car's starting position until the first contact.
#ifndef SHADOW_MATCHING
    m_info.m_cornerPoint = m_bodies[0].m_position;
#endif
}

inline void TVehicleCarMove::StopAttack() {
    m_vehicleAttack->ClearDamageCallback();
    m_vehicleAttack->ReleaseCollision();
}

void TVehicleCarMove::ReleaseAttack() {
    StopAttack();
    delete m_vehicleAttack;
}

void TVehicleCarMove::ChangeState(CarState state, int user) {
    if (state == m_bodies[0].m_state) {
        return;
    }

    switch (state) {
    case CAR_STATE_IDLE:
        m_camera.reset();
        break;
    case CAR_STATE_DRIVEN: {
        GamePeripheral *object = GamePeripheralSingleton::Instance();
        m_pad = object->m_userPads[user];
        m_camera = boost::shared_ptr<TVehicleCamera>(new TVehicleCamera(
            &m_info.m_cameraPosition, &m_bodies[0].m_rotation, s_params[m_carType].cameraOffset));
        /* Never true: the function has returned above when the car is driven already. */
        if (m_bodies[0].m_state == CAR_STATE_DRIVEN &&
            m_driverMotionRequest != CAR_DRIVER_MOTION_REQUEST_DAMAGE) {
            m_driverMotionRequest = CAR_DRIVER_MOTION_REQUEST_IDLE;
        }
        const CarMoveParams *param = &s_params[m_carType];
        CreateHitBox(0x200, CULLING_GROUP_PLAYER, 1.25f, 1.25f, param->boxScale);
        m_vehicleAttack->SetCollision(m_hitColli);
        m_vehicleAttack->SetDamageCallback(boost::bind(&TVehicleCarMove::OnDamage, this, _1));
        m_vehicleAttack->SetHitCallbacks(boost::bind(&TVehicleCarMove::OnHitBefore, this, _1),
                                         boost::bind(&TVehicleCarMove::OnHitAfter, this, _1));
        m_info.m_isStarting = true;
        break;
    }
    case CAR_STATE_UNUSED_3:
        m_camera.reset();
        break;
    }
    m_bodies[0].m_state = state;
}

void TVehicleCarMove::Update(float dt) {
    if (g_gameState.currentStage.IsStopped()) {
        return;
    }

    if (m_bodies[0].m_state == CAR_STATE_IDLE && !m_info.m_cornerHit &&
        m_bodies[0].m_wheels[1].m_airTime >= 0.1f) {
        boost::shared_ptr<TBlockManage::forBlockCheck> blockCheck(
            TBlockManage::CreateBlockCheck(&m_info.m_cornerPoint));
        if (TBlockManage::IsCheckLoading(blockCheck)) {
            return;
        }
    }

    BeginUpdate();
    switch (m_bodies[0].m_state) {
    case CAR_STATE_IDLE:
        memset(&m_bodies[0].m_input, 0, sizeof(m_bodies[0].m_input));
        UpdateDrive(dt);
        MoveWithCollision(dt);
        UpdatePosture(dt);
        UpdateMotions(dt);
        UpdateSound();
        break;
    case CAR_STATE_DRIVEN:
        UpdateInput(dt);
        UpdateDrive(dt);
        MoveWithCollision(dt);
        UpdatePosture(dt);
        PickUpWeapons(m_car, m_car->GetHitColli());
        UpdateMotions(dt);
        UpdateSound();
        break;
    }
    EndUpdate();
    if (m_bodies[0].m_state == CAR_STATE_DRIVEN) {
        CheckDeadSurface();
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
    m_updateCount++;
}

/* Places the models for this update (behaviour inferred): the common models, the models of the
 * damage level in use and the four tires. When the damage level has changed, it first loads the
 * models of the new level. Then it stores the place of the driver's seat and the point that the
 * camera follows. */
void TVehicleCarMove::UpdateModels() {
    CarBody *body = &m_bodies[0];
    int i;

    RwMatrix *bodyMatrix = RwMatrixCreate();
    RwV3d position = ToRwV3d(body->m_position);
    RwMatrixTranslate(bodyMatrix, &position, rwCOMBINEREPLACE);
    RotateZ(bodyMatrix, rwCOMBINEPRECONCAT, body->m_rotation.z);
    RotateX(bodyMatrix, rwCOMBINEPRECONCAT, body->m_rotation.x);
    RotateY(bodyMatrix, rwCOMBINEPRECONCAT, body->m_rotation.y);
    if (m_carType == CAR_TYPE_BIKE) {
        RotateZ(bodyMatrix, rwCOMBINEPRECONCAT, body->m_lean);
    }

    RwMatrix *partMatrix = RwMatrixCreate();
    RwV3d pivot = ToRwV3d(body->m_model.m_position);
    RwV3d lift = {0.0f, body->m_suspensionHeight, 0.0f};
    RotateX(partMatrix, rwCOMBINEREPLACE, -body->m_drift.m_tilt);
    RotateZ(partMatrix, rwCOMBINEPOSTCONCAT, body->m_lean);
    RotateX(partMatrix, rwCOMBINEPOSTCONCAT, body->m_suspensionPitch);
    RwMatrixTranslate(partMatrix, &lift, rwCOMBINEPOSTCONCAT);
    RotateY(partMatrix, rwCOMBINEPOSTCONCAT, body->m_model.m_rotation.y);
    RotateX(partMatrix, rwCOMBINEPOSTCONCAT, body->m_model.m_rotation.x);
    RotateZ(partMatrix, rwCOMBINEPOSTCONCAT, body->m_model.m_rotation.z);
    RwMatrixTranslate(partMatrix, &pivot, rwCOMBINEPOSTCONCAT);

    for (i = 0; i < CAR_COMMON_MODEL_COUNT; i++) {
        if (m_car->m_models.m_commonModels[i].m_clump != 0) {
            UpdateBlink(m_car->m_models.m_commonModels[i].m_clump);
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
        SetBrakeLights(body->m_input.m_brake);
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
            UpdateBlink(m_car->m_models.m_damageModels[level][i].m_clump);
            if (m_car->m_models.m_damageModels[level][i].m_motion != 0) {
                Vector3 partPosition;
                Vector3 partRotation;
                partPosition.x = body->m_model.m_position.x;
                partPosition.y = body->m_model.m_position.y;
                partPosition.z = body->m_model.m_position.z;
                Angle3 angles;
                Matrix34 matrix = Matrix34::RotationZ(body->m_model.m_rotation.z);
                matrix.RotateX(body->m_model.m_rotation.x);
                matrix.RotateY(body->m_model.m_rotation.y);
                matrix.Translate(Vector3(0.0f, body->m_suspensionHeight, 0.0f));
                matrix.RotateX(body->m_suspensionPitch);
                matrix.RotateZ(body->m_lean);
                matrix.RotateX(-body->m_drift.m_tilt);
                GetRotZXY(&angles, &matrix);
                partRotation.x = angles.x;
                partRotation.y = angles.y;
                partRotation.z = angles.z;
                stMtnSetPositionAndRotation(m_car->m_models.m_damageModels[level][i].m_motion,
                                            &partPosition, &partRotation, 1);
                stMtnRequestCurrentFrame(m_car->m_models.m_damageModels[level][i].m_motion, 0,
                                         body->m_motionFrame);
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

    if (body->m_input.m_brake != m_bodies[1].m_input.m_brake) {
        SetBrakeLights(body->m_input.m_brake);
    }

    for (int wheel = 0; wheel < 4; wheel++) {
        switch (wheel) {
        case 0: {
            RwFrame *frame = GetPartFrame(CAR_PART_FRONT_LEFT_TIRE);
            if (frame != 0) {
                RwV3d position = frame->modelling.pos;
                RwFrameRotate(frame, &s_xAxis, body->m_model.m_tireAngles[wheel] * (180.0f / g_pi),
                              rwCOMBINEREPLACE);
                RwFrameRotate(frame, &s_yAxis, m_drive.m_steeringAngle * (180.0f / g_pi),
                              rwCOMBINEPOSTCONCAT);
                RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
            }
            break;
        }
        case 1: {
            RwFrame *frame = GetPartFrame(CAR_PART_FRONT_RIGHT_TIRE);
            if (frame != 0) {
                RwV3d position = frame->modelling.pos;
                RwFrameRotate(frame, &s_xAxis, body->m_model.m_tireAngles[wheel] * (180.0f / g_pi),
                              rwCOMBINEREPLACE);
                RwFrameRotate(frame, &s_yAxis, m_drive.m_steeringAngle * (180.0f / g_pi),
                              rwCOMBINEPOSTCONCAT);
                RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
            }
            break;
        }
        case 2: {
            RwFrame *frame = GetPartFrame(CAR_PART_REAR_LEFT_TIRE);
            if (frame != 0) {
                RwV3d position = frame->modelling.pos;
                RwFrameRotate(frame, &s_xAxis, body->m_model.m_tireAngles[wheel] * (180.0f / g_pi),
                              rwCOMBINEREPLACE);
                RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
            }
            break;
        }
        case 3: {
            RwFrame *frame = GetPartFrame(CAR_PART_REAR_RIGHT_TIRE);
            if (frame != 0) {
                RwV3d position = frame->modelling.pos;
                RwFrameRotate(frame, &s_xAxis, body->m_model.m_tireAngles[wheel] * (180.0f / g_pi),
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
        m_seat.m_position.x = ltm->pos.x;
        m_seat.m_position.y = ltm->pos.y;
        m_seat.m_position.z = ltm->pos.z;
    }

    Matrix34 matrix = Matrix34::RotationZ(body->m_model.m_rotation.z);
    matrix.RotateX(body->m_model.m_rotation.x);
    matrix.RotateY(body->m_model.m_rotation.y);
    matrix.RotateX(body->m_suspensionPitch);
    matrix.RotateZ(body->m_lean);
    matrix.RotateX(-body->m_drift.m_tilt);
    GetRotZXY(&m_seat.m_rotation, &matrix);

    const CarMoveParams *param = &s_params[m_carType];
    m_info.m_cameraPosition.x = body->m_position.x;
    m_info.m_cameraPosition.z = body->m_position.z;
    m_info.m_cameraPosition.y = body->m_position.y + param->cameraHeight;
}

/* The car's command handler (behaviour inferred): SetAngleCommand sets the yaw, ClrVelocityCommand
 * zeroes the body's velocity, speed and the wheels' velocities, SetVelocityCommand sets them from
 * half its velocity and turns the body to face it; each of them marks the command as received (a
 * DamageCommand is ignored). A command that is not marked goes on to
 * TVehicleBase::ForwardCommandToDriver. The casts are tested. */
void TVehicleCarMove::OnCommand(CharCommand *command) {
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
        m_bodies[0].m_speed = 0.0f;
        m_bodies[0].m_velocity = Vector3(0.0f, 0.0f, 0.0f);
        m_bodies[0].m_wheels[0].m_velocity = Vector3(0.0f, 0.0f, 0.0f);
        m_bodies[0].m_wheels[1].m_velocity = Vector3(0.0f, 0.0f, 0.0f);
        command->SetReceived();
        break;
    case CharCommand::TYPE_SET_VELOCITY: {
        SetVelocityCommand *velocity = dynamic_cast<SetVelocityCommand *>(command);
        if (velocity != 0) {
            m_bodies[0].m_velocity = velocity->m_velocity * s_velocityCommandScale;
            m_bodies[0].m_speed = m_bodies[0].m_velocity.Length();
            m_bodies[0].m_wheels[0].m_velocity = velocity->m_velocity * s_velocityCommandScale;
            m_bodies[0].m_wheels[1].m_velocity = velocity->m_velocity * s_velocityCommandScale;

            Matrix34 matrix = Matrix34::RotationX(-m_bodies[0].m_rotation.x);
            matrix.RotateZ(-m_bodies[0].m_rotation.z);
            Vector3 local(matrix.TransformDirection(velocity->m_velocity));
            Angle3 angles;
            GetAngleXY(-local, &angles.x, &angles.y);
            m_bodies[0].m_rotation.y = angles.y;
            UpdateWheelPositions();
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

/* Plays the car's looped sounds, and SE_WV48_CARBOUNCING once when a wheel has landed (behaviour
 * inferred). The owner key of a looped sound is this object's address plus the sound id (USA
 * (GUPE8P) 0x801BDAB4 adds 0x202C, SE_WV44_CARBRAKE, to this), so each car keeps its own slot for
 * an id. The sound manager only stores and compares the key (see AudioManager::Play), and the sums
 * lie past the end of the 0x2F0 byte object, so they are formed as std::uintptr_t integers and
 * never as object pointers. */
void TVehicleCarMove::UpdateSound() {
    if (m_bodies[0].m_state == CAR_STATE_DRIVEN && m_bodies[0].m_input.m_brake) {
        AudioManager::Instance()->Play(
            SE_WV44_CARBRAKE, 0,
            reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) +
                                           SE_WV44_CARBRAKE),
            SE_OPTION_RENEW, 0, 5);
    }
    /* The original tests the float by itself: compared with 0.0f, the function differs
     * in 3 words. */
    if (m_bodies[0].m_drift.m_time && m_bodies[0].m_state == CAR_STATE_DRIVEN) {
        int volume = 80.0f * (m_bodies[0].m_drift.m_time / 60.0f) + 47.0f;
        if (volume > 127) {
            volume = 127;
        }
        AudioManager::Instance()->Play(
            SE_WV59_BIKESLIP, 0,
            reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) +
                                           SE_WV59_BIKESLIP),
            SE_OPTION_RENEW, volume, 3);
    }
    if (m_drive.m_landed) {
        AudioManager::Instance()->Play(SE_WV48_CARBOUNCING, 0, 0);
        m_drive.m_landed = false;
    }
    if (m_bodies[0].m_state == CAR_STATE_DRIVEN) {
        if (m_info.m_isStarting) {
            int volume = -127.0f * (std::fabs(m_bodies[0].m_speed) / 2.0f);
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
        if (!m_info.m_isStarting) {
            int volume = 127.0f * (std::fabs(m_bodies[0].m_speed) / 2.0f) + -127.0f;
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

/* Reads the driver's pad (behaviour inferred): the stick's x steers, A accelerates, X brakes, the
 * stick's y above 0.45 reverses, and X pressed below s_slowSpeed lets the driver get off. */
void TVehicleCarMove::UpdateInput(float dt) {
    CarBody *body = &m_bodies[0];

    float stickX = GamePeripheralSingleton::Instance()->GetStickX(m_pad);
    body->m_input.m_steering =
        InterDivPosF(stickX, body->m_input.m_steering, s_steeringWeight, 1.0f);

    if (GamePeripheralSingleton::Instance()->IsHeld(m_pad, PadState::BUTTON_A)) {
        body->m_input.m_accelerator = true;
        body->m_input.m_acceleratorAmount =
            InterDivPosF(1.0f, body->m_input.m_acceleratorAmount, s_acceleratorPressWeight, 1.0f);
    } else {
        body->m_input.m_accelerator = false;
        body->m_input.m_acceleratorAmount =
            InterDivPosF(0.0f, body->m_input.m_acceleratorAmount, s_acceleratorReleaseWeight, 1.0f);
    }

    if (GamePeripheralSingleton::Instance()->IsPressed(m_pad, PadState::BUTTON_A)) {
        body->m_input.m_acceleratorPressed = true;
        if (m_info.m_isStarting) {
            m_info.m_isStarting = false;
        }
    } else {
        body->m_input.m_acceleratorPressed = false;
    }

    if (GamePeripheralSingleton::Instance()->IsHeld(m_pad, PadState::BUTTON_X)) {
        body->m_input.m_brake = true;
        body->m_input.m_brakeAmount =
            InterDivPosF(1.0f, body->m_input.m_brakeAmount, s_brakePressWeight, 1.0f);
    } else {
        body->m_input.m_brake = false;
        body->m_input.m_brakeAmount =
            InterDivPosF(0.0f, body->m_input.m_brakeAmount, s_brakeReleaseWeight, 1.0f);
    }

    if (GamePeripheralSingleton::Instance()->GetStickY(m_pad) > 0.45f) {
        body->m_input.m_reverse = true;
        body->m_input.m_reverseAmount =
            InterDivPosF(1.0f, body->m_input.m_reverseAmount, s_reversePressWeight, 1.0f);
        if (m_info.m_isStarting) {
            m_info.m_isStarting = false;
        }
    } else {
        body->m_input.m_reverse = false;
        body->m_input.m_reverseAmount =
            InterDivPosF(0.0f, body->m_input.m_reverseAmount, s_reverseReleaseWeight, 1.0f);
    }

    if (GamePeripheralSingleton::Instance()->IsPressed(m_pad, PadState::BUTTON_X) &&
        std::fabs(body->m_speed) < s_slowSpeed) {
        body->m_input.m_getOff = true;
    } else {
        body->m_input.m_getOff = false;
    }
}

inline void TVehicleCarMove::LowerTilt(float dt) {
    CarBody *body = &m_bodies[0];
    const CarMoveParams *param = &s_params[m_carType];
    body->m_drift.m_tilt -= param->driftTiltSpeed * dt;
    if (body->m_drift.m_tilt < 0.0f) {
        body->m_drift.m_tilt = 0.0f;
    }
}

inline void TVehicleCarMove::RaiseTilt(float dt) {
    CarBody *body = &m_bodies[0];
    const CarMoveParams *param = &s_params[m_carType];
    body->m_drift.m_tilt += param->driftTiltSpeed * dt;
    if (body->m_drift.m_tilt >= param->driftTilt) {
        body->m_drift.m_tilt = param->driftTilt;
    }
}

/* Decides whether the car drifts (behaviour inferred):
 * - Without a wheel on the ground, the three times go back to 0.
 * - In a drift, the tilt goes back. The drift ends when the accelerator is pressed anew, or when
 *   the updates in which the car moved slowly, backwards or hardly sideways add up to
 *   driftRecoverTime. The car slides from then on (CarUpdateInfo::m_isSliding).
 * - After driftCoastTime without the accelerator, the car tilts forward. If the accelerator is held
 *   now, the drift starts with the stick more than 0.4 to the side; without that, or below
 *   driftSpeed, the times go back to 0.
 * - Otherwise the tilt goes back; from driftSpeed on, the time without the accelerator counts. */
void TVehicleCarMove::UpdateDrift(float dt) {
    CarBody *body = &m_bodies[0];
    const CarMoveParams *param = &s_params[m_carType];
    if (!IsWheelOnGround(body, &body->m_wheels[0]) && !IsWheelOnGround(body, &body->m_wheels[1])) {
        body->m_drift.m_time = 0.0f;
        body->m_drift.m_coastTime = 0.0f;
        body->m_drift.m_recoverTime = 0.0f;
        return;
    }

    if (body->m_drift.m_time > 0.0f) {
        body->m_drift.m_time += dt;
        LowerTilt(dt);
        if (body->m_input.m_acceleratorPressed) {
            body->m_drift.m_time = 0.0f;
            body->m_drift.m_coastTime = 0.0f;
            body->m_drift.m_recoverTime = 0.0f;
            m_info.m_isSliding = true;
        }
        if (std::fabs(body->m_drift.m_localVelocity.x) < param->driftSideSpeed ||
            body->m_speed < s_slowSpeed) {
            body->m_drift.m_recoverTime += dt;
            if (body->m_drift.m_recoverTime >= param->driftRecoverTime) {
                body->m_drift.m_time = 0.0f;
                body->m_drift.m_coastTime = 0.0f;
                body->m_drift.m_recoverTime = 0.0f;
                m_info.m_isSliding = true;
            }
        }
    } else if (body->m_drift.m_coastTime >= param->driftCoastTime) {
        RaiseTilt(dt);
        if (body->m_speed >= param->driftSpeed) {
            if (body->m_input.m_accelerator) {
                if (std::fabs(GamePeripheralSingleton::Instance()->GetStickX(m_pad)) > 0.4f) {
                    body->m_drift.m_time += dt;
                } else {
                    body->m_drift.m_time = 0.0f;
                    body->m_drift.m_coastTime = 0.0f;
                    body->m_drift.m_recoverTime = 0.0f;
                }
            }
        } else {
            body->m_drift.m_time = 0.0f;
            body->m_drift.m_coastTime = 0.0f;
            body->m_drift.m_recoverTime = 0.0f;
        }
    } else {
        LowerTilt(dt);
        if (body->m_speed >= param->driftSpeed && !body->m_input.m_accelerator) {
            body->m_drift.m_coastTime += dt;
        } else {
            body->m_drift.m_time = 0.0f;
            body->m_drift.m_coastTime = 0.0f;
            body->m_drift.m_recoverTime = 0.0f;
        }
    }
}

Vector3 TVehicleCarMove::GetWheelAcceleration(CarWheel *wheel, const Matrix34 *matrix) {
    const CarMoveParams *param = &s_params[m_carType];
    CarBody *body = &m_bodies[0];
    float previous = m_bodies[1].m_speed;
    Vector3 forward(matrix->TransformDirection(Vector3(0.0f, 0.0f, -1.0f)));
    Vector3 up(matrix->TransformDirection(Vector3(0.0f, 1.0f, 0.0f)));
    Vector3 right(matrix->TransformDirection(Vector3(1.0f, 0.0f, 0.0f)));
    Vector3 push(g_zeroVector);

    if (IsWheelOnGround(body, wheel)) {
        if (body->m_input.m_reverse && previous < s_slowSpeed) {
            push = forward * -param->reverseAcceleration * body->m_input.m_reverseAmount;
        }
        if (body->m_input.m_accelerator && previous > -s_slowSpeed && previous < param->maxSpeed) {
            push = forward * param->acceleration * body->m_input.m_acceleratorAmount;
        }
    }

    if (IsWheelOnGround(body, wheel)) {
        push += Vector3(0.0f, param->gravity, 0.0f);
        if (!wheel->m_flags.Test(CarWheel::FLAG_STEEP) && !m_info.m_isSliding) {
            SplitVector(0, &wheel->m_velocity, wheel->m_velocity, right);
        }
    } else {
        push += Vector3(0.0f, param->gravity, 0.0f);
    }
    return push;
}

void TVehicleCarMove::IntegrateWheel(float dt, CarWheel *wheel, const Vector3 *acceleration,
                                     const Vector3 *side) {
    const CarMoveParams *param = &s_params[m_carType];
    CarBody *body = &m_bodies[0];
    if (wheel->m_flags.Test(CarWheel::FLAG_GROUND)) {
        if (m_bodies[0].m_state == CAR_STATE_DRIVEN) {
            if (IsWheelOnGround(body, wheel) && !body->m_input.m_brake) {
                if (m_info.m_isSliding) {
                    Vector3 velocityAlong;
                    Vector3 velocityAcross;
                    SplitVector(&velocityAlong, &velocityAcross, wheel->m_velocity, *side);
                    Vector3 accelerationAlong;
                    Vector3 accelerationAcross;
                    SplitVector(&accelerationAlong, &accelerationAcross, *acceleration, *side);
                    IntegrateMotion(&wheel->m_position, &velocityAlong, &accelerationAlong,
                                    param->brakeDrag, dt);
                    IntegrateMotion(&wheel->m_position, &velocityAcross, &accelerationAcross,
                                    param->forwardDrag, dt);
                    wheel->m_velocity = velocityAlong + velocityAcross;
                } else {
                    IntegrateMotion(&wheel->m_position, &wheel->m_velocity, acceleration,
                                    param->forwardDrag, dt);
                }
            } else {
                IntegrateMotion(&wheel->m_position, &wheel->m_velocity, acceleration,
                                param->brakeDrag * body->m_input.m_brakeAmount + param->driftDrag,
                                dt);
            }
        } else {
            IntegrateMotion(&wheel->m_position, &wheel->m_velocity, acceleration,
                            5.0f * param->brakeDrag, dt);
        }
    } else {
        Vector3 velocityAcross;
        Vector3 velocityAlong;
        SplitVector(&velocityAlong, &velocityAcross, wheel->m_velocity, Vector3(0.0f, -1.0f, 0.0f));
        Vector3 accelerationAcross;
        Vector3 accelerationAlong;
        SplitVector(&accelerationAlong, &accelerationAcross, *acceleration,
                    Vector3(0.0f, -1.0f, 0.0f));
        IntegrateMotion(&wheel->m_position, &velocityAcross, &accelerationAcross, 3.75f, dt);
        IntegrateMotion(&wheel->m_position, &velocityAlong, &accelerationAlong, 0.6667f, dt);
        wheel->m_velocity = velocityAcross + velocityAlong;
    }
}

void TVehicleCarMove::IntegrateDriftingWheel(float dt, CarWheel *wheel, const Vector3 *acceleration,
                                             const Vector3 *side) {
    const CarMoveParams *param = &s_params[m_carType];
    CarBody *body = &m_bodies[0];
    if (wheel->m_flags.Test(CarWheel::FLAG_GROUND)) {
        if (IsWheelOnGround(body, wheel) && !body->m_input.m_brake) {
            Vector3 velocityAlong;
            Vector3 velocityAcross;
            SplitVector(&velocityAlong, &velocityAcross, wheel->m_velocity, *side);
            Vector3 accelerationAlong;
            Vector3 accelerationAcross;
            SplitVector(&accelerationAlong, &accelerationAcross, *acceleration, *side);
            IntegrateMotion(&wheel->m_position, &velocityAlong, &accelerationAlong,
                            param->driftDrag, dt);
            IntegrateMotion(&wheel->m_position, &velocityAcross, &accelerationAcross,
                            param->forwardDrag, dt);
            wheel->m_velocity = velocityAlong + velocityAcross;
        } else {
            IntegrateMotion(&wheel->m_position, &wheel->m_velocity, acceleration,
                            param->brakeDrag * body->m_input.m_brakeAmount + param->driftDrag, dt);
        }
    } else {
        Vector3 velocityAcross;
        Vector3 velocityAlong;
        SplitVector(&velocityAlong, &velocityAcross, wheel->m_velocity, Vector3(0.0f, -1.0f, 0.0f));
        Vector3 accelerationAcross;
        Vector3 accelerationAlong;
        SplitVector(&accelerationAlong, &accelerationAcross, *acceleration,
                    Vector3(0.0f, -1.0f, 0.0f));
        IntegrateMotion(&wheel->m_position, &velocityAcross, &accelerationAcross, 3.75f, dt);
        IntegrateMotion(&wheel->m_position, &velocityAlong, &accelerationAlong, 0.6667f, dt);
        wheel->m_velocity = velocityAcross + velocityAlong;
    }
}

float TVehicleCarMove::GetSteeringAngle() {
    const CarMoveParams *param = &s_params[m_carType];
    float speed = std::fabs(m_bodies[0].m_speed);
    if (speed < param->steeringFastSpeed) {
        float t = speed / param->steeringFastSpeed;
        return 0.033333f *
               (-m_bodies[0].m_input.m_steering *
                ((1.0f - t) * (param->steeringSlow - param->steeringFast) + param->steeringFast));
    }
    return 0.033333f * (-m_bodies[0].m_input.m_steering * param->steeringFast);
}

/* Accelerates the wheels for one update (behaviour inferred), after letting the driver get off and
 * after UpdateDrift:
 * - When the car was drifting in the update before, the steering turns the body. Both wheels get
 *   driftAcceleration along the body's forward axis and gravity along its up axis while the
 *   accelerator is held, and nothing otherwise.
 * - When it was not, each wheel gets the acceleration of GetWheelAcceleration, the front one for
 *   the direction that it is steered in. If only one wheel is on the ground, the other one gets the
 *   acceleration of both. A slide ends once the sideways speed is below 0.1.
 * In both cases it then takes the speed from the velocity and asks for the driver's motion: right
 * or left by the sideways velocity of a drift; without one, back below a speed of -60, cruise above
 * a quarter of maxSpeed, and idle otherwise. */
void TVehicleCarMove::UpdateDrive(float dt) {
    const CarMoveParams *param = &s_params[m_carType];
    CarBody *body = &m_bodies[0];

    if (body->m_input.m_getOff) {
        MakeDriverGetOff();
    }

    Matrix34 rotation = Matrix34::RotationZ(body->m_rotation.z);
    rotation.RotateX(body->m_rotation.x);
    rotation.RotateY(body->m_rotation.y);
    Vector3 forward = rotation.TransformDirection(Vector3(0.0f, 0.0f, -1.0f));
    Vector3 up = rotation.TransformDirection(Vector3(0.0f, 1.0f, 0.0f));
    Vector3 side = rotation.TransformDirection(Vector3(1.0f, 0.0f, 0.0f));
    UpdateDrift(dt);

    Matrix34 inverse = Matrix34::RotationY(-body->m_rotation.y);
    inverse.RotateX(-body->m_rotation.x);
    inverse.RotateZ(-body->m_rotation.z);
    body->m_drift.m_localVelocity = inverse.TransformDirection(body->m_velocity);

    if (m_bodies[1].m_drift.m_time > 0.0f) {
        Vector3 acceleration(g_zeroVector);
        float turn = -body->m_input.m_steering * param->steeringFast * param->driftSteering * dt *
                     param->driftTurnRate;
        body->m_rotation.y += turn;
        UpdateWheelPositions();
        m_drive.m_steeringAngle = GetSteeringAngle();
        if (body->m_input.m_accelerator) {
            acceleration = forward * param->driftAcceleration * body->m_input.m_acceleratorAmount +
                           up * param->gravity;
        }
        IntegrateDriftingWheel(dt, &body->m_wheels[0], &acceleration, &side);
        IntegrateDriftingWheel(dt, &body->m_wheels[1], &acceleration, &side);
        body->m_speed = body->m_velocity.Length();
        if (Dot(body->m_velocity, forward) < 0.0f) {
            body->m_speed *= -1.0f;
        }
        if (body->m_drift.m_localVelocity.x > 0.0f) {
            if (m_bodies[0].m_state == CAR_STATE_DRIVEN &&
                m_driverMotionRequest != CAR_DRIVER_MOTION_REQUEST_DAMAGE) {
                m_driverMotionRequest = CAR_DRIVER_MOTION_REQUEST_CRUISE_RIGHT;
            }
        } else {
            if (m_bodies[0].m_state == CAR_STATE_DRIVEN &&
                m_driverMotionRequest != CAR_DRIVER_MOTION_REQUEST_DAMAGE) {
                m_driverMotionRequest = CAR_DRIVER_MOTION_REQUEST_CRUISE_LEFT;
            }
        }
        m_drive.m_velocity = body->m_velocity;
        m_drive.m_speed = body->m_speed;
    } else {
        if (m_info.m_isSliding && std::fabs(body->m_drift.m_localVelocity.x) < 0.1f) {
            m_info.m_isSliding = false;
        }
        Vector3 pushes[2];
        pushes[1] = GetWheelAcceleration(&body->m_wheels[1], &rotation);
        /* The result is not used, as in the original (USA (GUPE8P) 0x801BCC60). */
        std::fabs(body->m_speed);
        float steering = GetSteeringAngle();
        m_drive.m_steeringAngle = steering;
        Matrix34 steered = rotation * Matrix34::RotationY(steering);
        pushes[0] = GetWheelAcceleration(&body->m_wheels[0], &steered);
        if (!IsWheelOnGround(body, &body->m_wheels[1]) &&
            IsWheelOnGround(body, &body->m_wheels[0])) {
            pushes[1] += pushes[0];
        } else if (!IsWheelOnGround(body, &body->m_wheels[0]) &&
                   IsWheelOnGround(body, &body->m_wheels[1])) {
            pushes[0] += pushes[1];
        }
        IntegrateWheel(dt, &body->m_wheels[0], &pushes[0], &side);
        IntegrateWheel(dt, &body->m_wheels[1], &pushes[1], &side);
        body->m_speed = body->m_velocity.Length();
        if (Dot(body->m_velocity, forward) < 0.0f) {
            body->m_speed *= -1.0f;
        }
        if (body->m_speed < -60.0f) {
            if (m_bodies[0].m_state == CAR_STATE_DRIVEN &&
                m_driverMotionRequest != CAR_DRIVER_MOTION_REQUEST_DAMAGE) {
                m_driverMotionRequest = CAR_DRIVER_MOTION_REQUEST_CRUISE_BACK;
            }
        } else if (body->m_speed > param->maxSpeed / 4.0f) {
            if (m_bodies[0].m_state == CAR_STATE_DRIVEN &&
                m_driverMotionRequest != CAR_DRIVER_MOTION_REQUEST_DAMAGE) {
                m_driverMotionRequest = CAR_DRIVER_MOTION_REQUEST_CRUISE;
            }
        } else {
            if (m_bodies[0].m_state == CAR_STATE_DRIVEN &&
                m_driverMotionRequest != CAR_DRIVER_MOTION_REQUEST_DAMAGE) {
                m_driverMotionRequest = CAR_DRIVER_MOTION_REQUEST_IDLE;
            }
        }
        m_drive.m_velocity = body->m_velocity;
        m_drive.m_speed = body->m_speed;
    }
}

/* Advances the motions for one update (behaviour inferred). It turns the tires and moves the motion
 * of the damaged models on: once for each model of the damage level that has a motion, and back to
 * its start frame at its end. Then it sends the driver the motion that m_driverMotionRequest asks
 * for, unless that is the last one or the damage motion is still playing. Without a driver nothing
 * is sent, and the timer of the damage motion does not start, but the request counts as done.
 *
 * Unchecked contracts: m_car must be valid, the damage level in range and maxSpeed not zero. */
void TVehicleCarMove::UpdateMotions(float dt) {
    CarBody *body = &m_bodies[0];
    const CarMoveParams *param = &s_params[m_carType];

    for (int i = 0; i < 4; i++) {
        body->m_model.m_tireAngles[i] += param->tireSpin * (m_drive.m_speed * dt);
    }

    if (body->m_damageLevel != CAR_DAMAGE_0) {
        for (int i = 0; i < CAR_DAMAGE_MODEL_COUNT; i++) {
            if (m_car->m_models.m_damageModels[body->m_damageLevel][i].m_motion != 0) {
                MotionRange range;
                stMtnGetRange(m_car->m_models.m_damageModels[body->m_damageLevel][i].m_motion, 0,
                              &range);
                if (range.endFrame > 0.0f) {
                    body->m_motionFrame +=
                        param->bodyMotionSpeed * (m_drive.m_speed / param->maxSpeed);
                    if (body->m_motionFrame >= range.endFrame) {
                        body->m_motionFrame = range.startFrame;
                    }
                }
            }
        }
    }

    if (m_damageMotionTimer != 0) {
        m_damageMotionTimer--;
        if (m_damageMotionTimer == 0) {
            m_driverMotion = CAR_DRIVER_MOTION_REQUEST_NONE;
        }
    }

    if (m_bodies[0].m_state == CAR_STATE_DRIVEN && m_damageMotionTimer == 0 &&
        m_driverMotionRequest != m_driverMotion) {
        boost::shared_ptr<CharInfo> driver = m_car->GetDriver().lock();
        switch (m_driverMotionRequest) {
        case CAR_DRIVER_MOTION_REQUEST_CRUISE:
            if (driver) {
                driver->ReceiveCommand(new Player::SetExternalMotionCommand(
                    *CarDriverMotionsSingleton::Instance()->Get(m_carType,
                                                                CAR_DRIVER_MOTION_CRUISE),
                    0.0f, 4));
            }
            break;
        case CAR_DRIVER_MOTION_REQUEST_CRUISE_BACK:
            if (driver) {
                driver->ReceiveCommand(new Player::SetExternalMotionCommand(
                    *CarDriverMotionsSingleton::Instance()->Get(m_carType,
                                                                CAR_DRIVER_MOTION_CRUISE_BACK),
                    0.0f, 4));
            }
            break;
        case CAR_DRIVER_MOTION_REQUEST_CRUISE_LEFT:
            if (driver) {
                driver->ReceiveCommand(new Player::SetExternalMotionCommand(
                    *CarDriverMotionsSingleton::Instance()->Get(m_carType,
                                                                CAR_DRIVER_MOTION_CRUISE_LEFT),
                    0.0f, 4));
            }
            break;
        case CAR_DRIVER_MOTION_REQUEST_CRUISE_RIGHT:
            if (driver) {
                driver->ReceiveCommand(new Player::SetExternalMotionCommand(
                    *CarDriverMotionsSingleton::Instance()->Get(m_carType,
                                                                CAR_DRIVER_MOTION_CRUISE_RIGHT),
                    0.0f, 4));
            }
            break;
        case CAR_DRIVER_MOTION_REQUEST_DAMAGE:
            if (driver) {
                m_damageMotionTimer = 60;
                driver->ReceiveCommand(new Player::SetExternalMotionCommand(
                    *CarDriverMotionsSingleton::Instance()->Get(m_carType,
                                                                CAR_DRIVER_MOTION_DAMAGE),
                    0.0f, 4));
            }
            break;
        case CAR_DRIVER_MOTION_REQUEST_IDLE:
            if (driver) {
                driver->ReceiveCommand(new Player::SetExternalMotionCommand(
                    *CarDriverMotionsSingleton::Instance()->Get(m_carType, CAR_DRIVER_MOTION_IDLE),
                    0.0f, 4));
            }
            break;
        }
        m_driverMotion = m_driverMotionRequest;
        m_driverMotionRequest = CAR_DRIVER_MOTION_REQUEST_NONE;
    }
}

void TVehicleCarMove::CheckDeadSurface() {
    Line segment;
    segment.start = m_bodies[1].m_position;
    segment.end = m_bodies[0].m_position;
    if (HitsDeadSurface(segment)) {
        StopAttack();
        CreateHitBox(0x203, CULLING_GROUP_TRIGGER, 1.0f, 1.0f, 1.0f);
        m_car->KillDriver();
    }
}

void TVehicleCarMove::CreateCornerEffects() {
    for (int i = 0; i <= 3; i++) {
        m_cornerEffects[i] = boost::shared_ptr<CollisionEffect>(new CollisionEffect);
    }
}

void TVehicleCarMove::UpdateBlink(RpClump *clump) {
    if (m_bodies[0].m_damageTimer != m_bodies[1].m_damageTimer) {
        if (m_bodies[0].m_damageTimer & 1) {
            objRpClumpForAllAtomicsToHide(clump);
        } else {
            objRpClumpForAllAtomicsToRender(clump);
            SetBrakeLights(m_bodies[0].m_input.m_brake);
        }
    }
}

void TVehicleCarMove::MoveWheel(float dt, CarWheel *wheel, Vector3 *position) {
    const CarMoveParams *param = &s_params[m_carType];
    Vector3 movement = wheel->m_position - *position;
    if (IsWheelOnGround(&m_bodies[0], wheel)) {
        float along = Dot(movement, wheel->m_groundNormal);
        movement -= wheel->m_groundNormal * along;
        movement += wheel->m_groundNormal * param->downSpeed * dt;
    } else {
        movement.y += param->downSpeed * dt;
    }

    Vector3 hitPoint;
    SweepWheel(&hitPoint, &wheel->m_groundNormal, m_car, position, &movement, &wheel->m_flags,
               param->wheelRadius, 0);
    if (movement.Length() != 0.0f) {
        SplitVector(&wheel->m_velocity, 0, wheel->m_velocity, movement.Normalized());
    }
}

/* Clips motion so that sphere, moved by it, stops where it touches other, then moves sphere by the
 * clipped motion (behaviour inferred; see SweepSpherePoint). */
void TVehicleCarMove::ClipWheelMotion(Sphere *sphere, Vector3 *motion, const Sphere *other) {
    float radius = sphere->radius + other->radius;
    Vector3 offset(sphere->center - other->center);
    RwV3d collisionMotion = ToRwV3d(*motion);
    RwV3d collisionOffset = ToRwV3d(offset);
    SweepSpherePoint(&collisionOffset, radius, &collisionMotion, 0);
    *motion = ToVector3(&collisionMotion);
    sphere->center += *motion;
}

/* Moves the body for one update (behaviour inferred). The wheel that goes first (the front one when
 * the speed is positive) moves from its previous position towards its new one as far as the world
 * allows (MoveWheel). The other one follows, but not into the first (ClipWheelMotion).
 *
 * The line between the two wheels gives the yaw and the pitch. The ground normal of a wheel on the
 * ground, the front one's if both are, gives the roll; in the air it comes from the body's up
 * vector and goes back to level. (The pitch that GetAngleXZ returns with it is not used.) From
 * these come the rotation, the up vector, the position, which lies wheelRadius below the middle of
 * the wheels, and, unless dt is 0, the velocities and the speed.
 *
 * The models' rotation then follows the body's, and they lean to the side with the turn and with
 * the sideways speed of a drift. A wheel that lands after s_minAirTime presses its suspension. If
 * no wheel is on the ground while m_drive.m_landed is set, as when the car lands on its side, the
 * car loses 5 of its health. */
void TVehicleCarMove::MoveWithCollision(float dt) {
    const CarMoveParams *param = &s_params[m_carType];
    CarBody *body = &m_bodies[0];
    CarBody *previous = &m_bodies[1];

    if (body->m_damageTimer != 0) {
        body->m_damageTimer--;
    }

    float radius;
    if (param->wheelRadius > param->halfWheelbase) {
        radius = param->halfWheelbase - s_wheelGap;
    } else {
        radius = param->wheelRadius;
    }

    Vector3 wheelPositions[2];
    if (body->m_speed > 0.0f) {
        wheelPositions[0] = previous->m_wheels[0].m_position;
        MoveWheel(dt, &body->m_wheels[0], &wheelPositions[0]);
        Sphere frontSphere(&wheelPositions[0], radius);
        Sphere rearSphere(&previous->m_wheels[1].m_position, radius);
        Vector3 motion = body->m_wheels[1].m_position - previous->m_wheels[1].m_position;
        ClipWheelMotion(&rearSphere, &motion, &frontSphere);
        body->m_wheels[1].m_position = rearSphere.center;
        wheelPositions[1] = previous->m_wheels[1].m_position;
        MoveWheel(dt, &body->m_wheels[1], &wheelPositions[1]);
    } else {
        wheelPositions[1] = previous->m_wheels[1].m_position;
        MoveWheel(dt, &body->m_wheels[1], &wheelPositions[1]);
        Sphere rearSphere(&wheelPositions[1], radius);
        Sphere frontSphere(&previous->m_wheels[0].m_position, radius);
        Vector3 motion = body->m_wheels[0].m_position - previous->m_wheels[0].m_position;
        ClipWheelMotion(&frontSphere, &motion, &rearSphere);
        body->m_wheels[0].m_position = frontSphere.center;
        wheelPositions[0] = previous->m_wheels[0].m_position;
        MoveWheel(dt, &body->m_wheels[0], &wheelPositions[0]);
    }

    Angle3 angles;
    Vector3 axis = wheelPositions[0] - wheelPositions[1];
    GetAngleXY(-axis, &angles.x, &angles.y);

    Vector3 up(g_zeroVector);
    if (IsWheelOnGround(body, &body->m_wheels[0]) || IsWheelOnGround(body, &body->m_wheels[1])) {
        if (IsWheelOnGround(body, &body->m_wheels[0])) {
            up += body->m_wheels[0].m_groundNormal;
        } else if (IsWheelOnGround(body, &body->m_wheels[1])) {
            up += body->m_wheels[1].m_groundNormal;
        }
        up.Normalize();
    } else {
        up = body->m_up;
    }

    Matrix34 inverse = Matrix34::RotationX(-angles.x);
    inverse.RotateY(-angles.y);
    up = inverse.TransformDirection(up);
    float pitch;
    GetAngleXZ(&up, &pitch, &angles.z);
    if (!IsWheelOnGround(body, &body->m_wheels[0]) && !IsWheelOnGround(body, &body->m_wheels[1])) {
        angles.z = InterDivAngF(0.0f, angles.z, 16.0f, 1.0f);
    }

    Matrix34 rotation = Matrix34::RotationY(angles.y);
    rotation.RotateX(angles.x);
    rotation.RotateZ(angles.z);
    GetRotYXZ(&body->m_rotation, &rotation);
    body->m_up = rotation.TransformDirection(Vector3(0.0f, 1.0f, 0.0f));
    Vector3 forward = rotation.TransformDirection(Vector3(0.0f, 0.0f, -1.0f));
    body->m_position = (wheelPositions[0] + wheelPositions[1]) * 0.5f;
    body->m_position += -body->m_up * param->wheelRadius;
    UpdateWheelPositions();

    if (dt != 0.0f) {
        body->m_velocity = (body->m_position - previous->m_position) * (1.0f / dt);
        body->m_speed = body->m_velocity.Length();
        if (Dot(body->m_velocity, forward) < 0.0f) {
            body->m_speed *= -1.0f;
        }
        body->m_wheels[0].m_velocity =
            (body->m_wheels[0].m_velocity +
             (body->m_wheels[0].m_position - previous->m_wheels[0].m_position) * (1.0f / dt)) *
            0.5f;
        body->m_wheels[1].m_velocity =
            (body->m_wheels[1].m_velocity +
             (body->m_wheels[1].m_position - previous->m_wheels[1].m_position) * (1.0f / dt)) *
            0.5f;
    }

    body->m_model.m_position = body->m_position;
    body->m_model.m_rotation.x =
        InterDivAngF(body->m_model.m_rotation.x, body->m_rotation.x, 2.0f, 1.0f);
    body->m_model.m_rotation.y = body->m_rotation.y;
    body->m_model.m_rotation.z =
        InterDivAngF(body->m_model.m_rotation.z, body->m_rotation.z, 2.0f, 1.0f);

    float turn = AngleDifference(body->m_rotation.y, previous->m_rotation.y);
    float lean = param->leanPerTurn * turn;
    if (previous->m_drift.m_time > 0.0f) {
        float extra = body->m_drift.m_localVelocity.x * param->leanPerSideSpeed;
        lean += extra;
    }
    if (lean < -param->maxLean) {
        lean = -param->maxLean;
    } else if (lean > param->maxLean) {
        lean = param->maxLean;
    }
    body->m_lean = InterDivAngF(lean, body->m_lean, 16.0f, 1.0f);

    for (int i = 0; i <= 1; i++) {
        if (body->m_wheels[i].m_flags.Test(CarWheel::FLAG_GROUND)) {
            if (body->m_wheels[i].m_airTime >= s_minAirTime) {
                m_drive.m_landed = true;
                body->m_wheels[i].m_suspension =
                    previous->m_wheels[i].m_velocity.y * s_landingSuspension;
                if (body->m_wheels[i].m_suspension < -s_maxSuspension) {
                    body->m_wheels[i].m_suspension = -s_maxSuspension;
                }
            }
            body->m_wheels[i].m_airTime = 0.0f;
        } else {
            body->m_wheels[i].m_airTime += dt;
        }
    }

    if (m_drive.m_landed && !IsWheelOnGround(body, &body->m_wheels[0]) &&
        !IsWheelOnGround(body, &body->m_wheels[1])) {
        m_car->AddHealth(-5.0f);
        body->m_damageTimer = 60;
        AudioManager::Instance()->Play(SE_WV47_CARDAMAGED, 0, 0);
        if (m_car->GetHealth() < 0.0f) {
            m_car->SetHealth(0.0f);
        }
    }
}

/* Updates the suspension (behaviour inferred): each wheel's swings back to 0 as a damped spring.
 * The mean of the two is the height of the models, and their difference gives the pitch. */
void TVehicleCarMove::UpdateSuspension() {
    const CarMoveParams *param = &s_params[m_carType];
    CarBody *body = &m_bodies[0];
    for (int i = 0; i < 2; i++) {
        float velocity = body->m_wheels[i].m_suspension - body->m_wheels[i].m_previousSuspension;
        float next =
            velocity * s_suspensionDamping + -body->m_wheels[i].m_suspension * s_suspensionSpring;
        body->m_wheels[i].m_previousSuspension = body->m_wheels[i].m_suspension;
        body->m_wheels[i].m_suspension = next;
    }
    body->m_suspensionHeight =
        0.5f * (body->m_wheels[0].m_suspension + body->m_wheels[1].m_suspension);

    Vector3 direction(0.0f, body->m_wheels[0].m_suspension - body->m_wheels[1].m_suspension,
                      2.0f * -param->halfWheelbase);
    Angle3 angles;
    GetAngleXY(direction, &angles.x, &angles.y);
    body->m_suspensionPitch = angles.x;
}

int TVehicleCarMove::GetHitDamage() const {
    const CarMoveParams *param = &s_params[m_carType];
    int damage = 0;
    if (m_bodies[0].m_state == CAR_STATE_DRIVEN) {
        damage = param->hitDamage * (2.0f * std::fabs(m_bodies[0].m_speed)) / param->maxSpeed;
        if (std::fabs(m_bodies[0].m_speed) > 0.2f * s_slowSpeed) {
            damage++;
        }
    }
    return damage;
}

void TVehicleCarMove::OnDamage(AttackCallbackParam &param) {
    if (m_bodies[0].m_damageTimer == 0) {
        m_car->AddHealth(-param.m_damage);
        if (m_car->GetHealth() > 0.0f) {
            param.m_result = ATTACK_RESULT_DAMAGED;
            AudioManager::Instance()->Play(SE_WV47_CARDAMAGED, 0, 0);
        } else {
            param.m_result = ATTACK_RESULT_DESTROYED;
            m_car->SetHealth(0.0f);
        }
        m_bodies[0].m_damageTimer = 60;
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
    m_drive.m_hitDamage = GetHitDamage();
    param.m_damage = m_drive.m_hitDamage;
}

void TVehicleCarMove::OnHitAfter(AttackCallbackParam &param) {
    m_drive.field_0x1C = true;
    switch (param.m_result) {
    case ATTACK_RESULT_DAMAGED:
        m_car->AddHealth(-m_drive.m_hitDamage);
        if (m_car->GetHealth() < 0.0f) {
            m_car->SetHealth(0.0f);
        }
        m_drive.field_0x1C = false;
        break;
    default:
        m_drive.field_0x1C = true;
        break;
    }
}

void TVehicleCarMove::UpdatePosture(float dt) {
    UpdateSuspension();
    CarBody *body = &m_bodies[0];
    if (body->m_wheels[0].m_flags.Test(CarWheel::FLAG_GROUND) &&
        body->m_wheels[1].m_flags.Test(CarWheel::FLAG_GROUND) &&
        !IsWheelOnGround(body, &body->m_wheels[0]) && !IsWheelOnGround(body, &body->m_wheels[1])) {
        body->m_overturnedTime += dt;
        if (body->m_overturnedTime >= s_overturnedTimeLimit) {
            m_car->SetHealth(0.0f);
        }
    }
}

void TVehicleCarMove::BeginUpdate() {
    m_bodies[1] = m_bodies[0];
    m_hitList.Decrement(1);
    m_hitList.RemoveExpired();
}

/* Ends the update (behaviour inferred). In the first two updates after Reset it takes the velocity
 * away. When a driven car has lost more than 100 of its speed in the update, the driver plays the
 * damage motion. The damage level comes from the health in thirds of maxHealth (CarDamageLevel).
 *
 * Then it looks for ground below one corner of the body, another one in each frame of the stage:
 * the four corners of bodyHalfExtents, or for the bike the middle of its front and of its rear end.
 * The search goes from the height of the body's position to one unit more than the half height
 * below it. While the car is faster than s_slowSpeed, the corner's effect plays where the ground
 * is; otherwise it stops.
 *
 * Unchecked contracts: m_car must be valid and maxHealth not zero. The health is truncated to whole
 * thirds; a health below minus a third of maxHealth would give a level above CAR_DAMAGE_2, which
 * UpdateMotions uses as an index (this file only stores values from 0 to the maximum: SetHealth
 * with 0 or the maximum, AddHealth, which clamps). */
void TVehicleCarMove::EndUpdate() {
    if (m_updateCount < 2) {
        m_bodies[0].m_velocity = Vector3(0.0f, 0.0f, 0.0f);
    }
    if (std::fabs(m_bodies[1].m_speed) - std::fabs(m_bodies[0].m_speed) > 100.0f &&
        m_bodies[0].m_state == CAR_STATE_DRIVEN &&
        m_driverMotionRequest != CAR_DRIVER_MOTION_REQUEST_DAMAGE) {
        m_driverMotionRequest = CAR_DRIVER_MOTION_REQUEST_DAMAGE;
    }

    const CarMoveParams *param = &s_params[m_carType];
    int thirds = m_car->GetHealth() / param->maxHealth / (1.0f / 3.0f);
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
            offset.y = -param->bodyHalfExtents->y;
            offset.z = -param->bodyHalfExtents->z;
            break;
        case 1:
            offset.x = 0.0f;
            offset.y = -param->bodyHalfExtents->y;
            offset.z = param->bodyHalfExtents->z;
            break;
        }
    } else {
        slot = g_gameState.clock.stageFrameCount & 3;
        switch (slot) {
        case 0:
            offset.x = -param->bodyHalfExtents->x;
            offset.y = -param->bodyHalfExtents->y;
            offset.z = -param->bodyHalfExtents->z;
            break;
        case 1:
            offset.x = param->bodyHalfExtents->x;
            offset.y = -param->bodyHalfExtents->y;
            offset.z = -param->bodyHalfExtents->z;
            break;
        case 2:
            offset.x = -param->bodyHalfExtents->x;
            offset.y = -param->bodyHalfExtents->y;
            offset.z = param->bodyHalfExtents->z;
            break;
        case 3:
            offset.x = param->bodyHalfExtents->x;
            offset.y = -param->bodyHalfExtents->y;
            offset.z = param->bodyHalfExtents->z;
            break;
        }
    }

    Matrix34 matrix = Matrix34::Translation(m_bodies[0].m_position);
    matrix.RotateZ(m_bodies[0].m_rotation.z);
    matrix.RotateX(m_bodies[0].m_rotation.x);
    matrix.RotateY(m_bodies[0].m_rotation.y);
    Vector3 point = matrix * offset;
    Line segment(point + m_bodies[0].m_up * param->bodyHalfExtents->y,
                 point - Vector3(0.0f, 1.0f, 0.0f));
    /* FindGround writes surfaceKind whenever it returns true (see its declaration). */
    u32 surfaceKind;
    m_info.m_cornerHit = FindGround(segment, &m_info.m_cornerPoint, &surfaceKind);
    if (m_cornerEffects[slot]) {
        if (m_info.m_cornerHit && std::fabs(m_bodies[0].m_speed) > s_slowSpeed) {
            m_cornerEffects[slot]->PlayContinuous(&m_info.m_cornerPoint, &m_bodies[0].m_up, 0,
                                                  surfaceKind);
        } else {
            m_cornerEffects[slot]->Stop();
        }
    }
}

void TVehicleCarMove::Reset(const Vector3 *position, const Angle3 *rotation) {
    const CarMoveParams *param = &s_params[m_carType];
    if (position != 0) {
        m_bodies[0].m_position = *position;
        m_bodies[0].m_model.m_position = *position;
    }
    if (rotation != 0) {
        m_bodies[0].m_rotation.x = rotation->x;
        m_bodies[0].m_rotation.y = rotation->y;
        m_bodies[0].m_rotation.z = rotation->z;
        m_bodies[0].m_model.m_rotation.x = rotation->x;
        m_bodies[0].m_model.m_rotation.y = rotation->y;
        m_bodies[0].m_model.m_rotation.z = rotation->z;
    }

    m_bodies[0].m_damageLevel = CAR_DAMAGE_0;
    m_bodies[0].m_speed = 0.0f;
    m_bodies[0].m_velocity = g_zeroVector;
    m_bodies[0].m_up.x = 0.0f;
    m_bodies[0].m_up.y = 1.0f;
    m_bodies[0].m_up.z = 0.0f;
    m_bodies[0].m_lean = 0.0f;
    m_bodies[0].m_suspensionPitch = 0.0f;
    m_bodies[0].m_overturnedTime = 0.0f;
    for (int i = 0; i <= 1; i++) {
        m_bodies[0].m_wheels[i].m_groundNormal = Vector3(0.0f, 1.0f, 0.0f);
        m_bodies[0].m_wheels[i].m_velocity = g_zeroVector;
        m_bodies[0].m_wheels[i].m_suspension = 0.0f;
        m_bodies[0].m_wheels[i].m_previousSuspension = 0.0f;
        m_bodies[0].m_wheels[i].m_airTime = 0.0f;
        m_bodies[0].m_wheels[i].m_flags.Clear();
    }
    m_bodies[1] = m_bodies[0];

    UpdateWheelPositions();
    SetBrakeLights(false);
    m_updateCount = 0;
    m_car->SetMaxHealth(param->maxHealth);
    m_car->SetHealth(param->maxHealth);
    m_info.m_cornerHit = false;
    m_info.m_isSliding = false;
}

void TVehicleCarMove::SetupColli() {
    const CarMoveParams *param = &s_params[m_carType];
    boost::weak_ptr<CharInfo> owner(boost::static_pointer_cast<CharInfo>(m_car->GetSelf().lock()));
    Vector3 size(*param->bodyHalfExtents);
    Vector3 center;
    center.x = center.z = 0.0f;
    center.y = size.y;
    size.x *= param->boxScale;
    size.z *= param->boxScale;
    m_rideColli = CharaColliManagerSingleton::Instance()->CreateBox(
        owner, size, 0, CULLING_GROUP_PLAYER, 0, center, g_zeroRotation, ROTATE_ORDER_XYZ);
    m_car->SetRideColli(m_rideColli);
    m_vehicleAttack = new Attack;
    m_vehicleAttack->SetVehicle(m_car);
    CreateHitBox(0x203, CULLING_GROUP_TRIGGER, 1.0f, 1.0f, 1.0f);
}

void TVehicleCarMove::CreateHitBox(int flags, int group, float scaleX, float scaleY, float scaleZ) {
    const CarMoveParams *param = &s_params[m_carType];
    boost::weak_ptr<CharInfo> owner(boost::static_pointer_cast<CharInfo>(m_car->GetSelf().lock()));
    Vector3 size(*param->bodyHalfExtents);
    Vector3 center;
    center.x = center.z = 0.0f;
    center.y = param->bodyHalfExtents->y;
    size.x *= scaleX;
    size.y *= scaleY;
    size.z *= scaleZ;
    m_hitColli = CharaColliManagerSingleton::Instance()->CreateBox(
        owner, size, flags, group, 0, center, g_zeroRotation, ROTATE_ORDER_XYZ);
    m_car->SetHitColli(m_hitColli);
}

void TVehicleCarMove::UpdateWheelPositions() {
    const CarMoveParams *param = &s_params[m_carType];
    Matrix34 matrix = Matrix34::Translation(m_bodies[0].m_position);
    matrix.RotateZ(m_bodies[0].m_rotation.z);
    matrix.RotateX(m_bodies[0].m_rotation.x);
    matrix.RotateY(m_bodies[0].m_rotation.y);
    m_bodies[0].m_wheels[0].m_position =
        matrix * Vector3(0.0f, param->wheelRadius, -param->halfWheelbase);
    m_bodies[0].m_wheels[1].m_position =
        matrix * Vector3(0.0f, param->wheelRadius, param->halfWheelbase);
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

void TVehicleCarMove::MakeDriverGetOff() {
    m_car->MakeDriverJump(0);
    ChangeState(CAR_STATE_IDLE, 0);
    StopAttack();
    CreateHitBox(0x203, CULLING_GROUP_TRIGGER, 1.0f, 1.0f, 1.0f);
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
 * 0x804CE738, 0x8053BE84, 0x8053BEA4). It stood between Reset and SweepSphere, because the constant
 * 0.1f lies between the constants of these two (0x805F5A8C). The value, its name and its limits are
 * unknown. The variable floats at the start of this file are likely candidates. The E3 2005
 * prototype (G9SJ8P) has the names at the same place (0x8042D004) and no such function either.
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

/* Matching workaround: stands in for a call in a function that the linker removed, perhaps
 * UnkDeadStripped_801BA558. The file's .bss (USA (GUPE8P) 0x80581068-0x805812D8) has two destructor
 * records in front of the vectors at its start and four behind them (0x80581110). The two are those
 * of the sound manager, which GameState.h brings (see LanguageSettings.h), and of the attack list's
 * node pool; three of the four belong to GamePeripheral, CharaColliManager and CollisionManager,
 * which functions here use. The fourth and 0x28 more bytes at the section's end fit the stage
 * action manager's record and static object, but no function here calls its accessor (Singleton.h
 * says why the linker keeps such copies). The place in the file is unknown. Revisit if a build that
 * keeps the function turns up. */
StageActionManager *UnkDeadStripped_801BA4F4() {
    return StageActionManager::Instance();
}

/* How far each hit pushes the sphere out along the hit's normal (name inferred, as in
 * Game/VehicleCollision.cpp). */
static const float s_hitSeparation = MetersToUnits(0.002f);

/* The car's version of SweepSphere in Game/VehicleCollision.cpp (behaviour inferred, as there): it
 * moves a sphere of the given radius from position along movement, pass after pass, and handles
 * each hit of a pass as that function does, with these differences:
 * - a hit on a box whose object is a CharaColliBaseCharInfo of a live WEIGHT gadget (ID_WEIGHT)
 *   with an attack collider (GetAttack) is skipped, after vehicle->SetHealth(0.0f);
 * - when ground is not null, a hit whose normal has dot products of at least 0.5 with (0, 1, 0) and
 *   with *ground (within 60 degrees of both, for unit vectors) adds that normal to a sum and stores
 *   the hit point in *hitPoint when hitPoint is not null; any other hit marks the sweep as steep;
 * - the normal of the hit's face is not copied, and maxHits counts passes, not hits;
 * - at the end it sets CarWheel::FLAG_GROUND when a hit counted as ground, and then stores the sum,
 *   normalised, in *ground; it sets FLAG_STEEP when the sweep was steep. It clears neither flag
 *   (SweepWheel does).
 * It stores the sphere's final centre in position and returns whether any pass hit something.
 *
 * Unchecked contracts: position, movement and flags must be valid; ground, hitPoint and hitOwner
 * may be null. vehicle is tested before GetRideColli, GetHitColli and OnCollision but not before
 * SetHealth, so a skipped hit with a null vehicle would call it through a null pointer; the only
 * caller, SweepWheel, passes the car's vehicle. As there, the cast of a live hit object to
 * CharaColliBaseCharInfo in the owner lookup is not tested. */
static bool SweepSphere(TVehicleBase *vehicle, u32 mask, Vector3 *position, Vector3 *movement,
                        float radius, bool bounces, boost::weak_ptr<CharInfo> *hitOwner,
                        int maxHits, BitSet32 *flags, Vector3 *ground, Vector3 *hitPoint) {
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
                    } else if (bounces) {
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
        flags->Set(CarWheel::FLAG_GROUND);
        if (ground != 0) {
            *ground = groundSum.Normalized();
        }
    }
    if (steep) {
        flags->Set(CarWheel::FLAG_STEEP);
    }
    return hit;
}

bool TVehicleCarMove::SweepWheel(Vector3 *hitPoint, Vector3 *ground, TVehicleBase *vehicle,
                                 Vector3 *position, Vector3 *movement, BitSet32 *flags,
                                 float radius, const Vector3 *defaultGround) {
    boost::weak_ptr<CharInfo> hitOwner;
    flags->Reset(CarWheel::FLAG_GROUND);
    flags->Reset(CarWheel::FLAG_STEEP);
    if (defaultGround != 0) {
        *ground = *defaultGround;
    } else {
        *ground = Vector3(0.0f, 1.0f, 0.0f);
    }
    return SweepSphere(vehicle, 0x1A93, position, movement, radius,
                       flags->Test(CarWheel::FLAG_BOUNCE), &hitOwner, 5, flags, ground, hitPoint);
}

bool TVehicleCarMove::IsWheelOnGround(const CarBody *body, const CarWheel *wheel) {
    const CarMoveParams *param = &s_params[m_carType];

    if (wheel->m_flags.Test(CarWheel::FLAG_GROUND)) {
        float alignment = Dot(wheel->m_groundNormal, body->m_up);
        if (alignment >= std::cos(param->maxSlope)) {
            return true;
        }
    }
    return false;
}

bool TVehicleCarMove::FindGround(Line segment, Vector3 *point, u32 *surfaceKind) {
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
            *surfaceKind = result->m_range->m_flags >> 28;
        }
        delete result;
        return true;
    }
    return false;
}

} // namespace Vehicle
