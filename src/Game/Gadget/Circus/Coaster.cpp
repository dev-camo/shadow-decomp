/* Coaster (class name from RTTI, file name inferred). While waiting at either end of a path, the
 * gadget can send the player a command to hang on. A ride in STATE_RIDDEN ends with a launch at the
 * configured speed and angle and a period of ignored input. STATE_EMPTY advances along the path
 * without sending those commands. The settings of the five stages with a coaster (CoasterStage)
 * select the paths and control how each ride ends (behaviour inferred). Definitions are in reverse
 * address order because of deferred inlining. */
#include "Game/Math/AdjustAngle.h"
#include "Game/Camera/CameraModeUser.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Camera/ExternalCameraRequest.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Path/PathCtrl.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/Target.h"
#include "Game/Camera/StageBaseCamera.h"
#include "Game/Camera/StageCameraSystem.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetData.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Math/NearZero.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cmath>

using PJSCamera::StageCameraSystem;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CreateCameraModeUser;
using SonicteamUSA::System::CharaColli::CharaColliBase;

using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeUser;

/* What differs between the stages with a coaster: a row of s_stages (names inferred from the
 * uses). */
struct CoasterStage {
    /* 0x00 */ Stage::Id stage;
    /* The height at which the player hangs, measured from the path; negative is below it. */
    /* 0x04 */ float hangHeight;
    /* 0x08 */ u32 pathCount;
    /* 0x0C */ const s32 *paths; /* the number of each path */
    /* The coaster follows only the y angle of the path's rotation and stays upright. */
    /* 0x10 */ bool yawOnly;
    /* 0x11 */ bool blendRotation; /* AdvanceAlongPath gets it in STATE_EMPTY */
    /* 0x12 */ bool hasMotion;     /* the model's motion 0 plays in a loop during a ride */
    /* 0x13 */ bool canSwing;      /* an AccelerateInputCommand swings the coaster to the side */
    /* The coaster is gone after a ride; otherwise it waits at the end for the ride back. */
    /* 0x14 */ bool oneWay;
    /* Where the camera is during a ride and the point that it looks at, both measured from the
     * place where the player hangs while the coaster does not swing. */
    /* 0x18 */ float cameraOffsetY;
    /* 0x1C */ float cameraOffsetZ; /* positive is behind the player */
    /* 0x20 */ float lookOffsetY;
    /* 0x24 */ float cameraAdjustTime; /* the seconds in which the camera moves there */
    /* 0x28 */ const char *effectFile; /* the model that breaks after a one-way ride, or null */
};
CHECK_SIZEOF(CoasterStage, 0x2C);

/* The radius of the collision sphere (name inferred). */
static const float s_colliRadius = MetersToUnits(1.0f);

/* The preload hook must select a row before construction. ReadOwner and the callbacks use
 * this pointer unchecked. All five rows have at least one path. */
static const CoasterStage *s_stage;

/* The gadget parameters in the order of the descriptor's table below. */
struct CoasterParams {
    /* 0x00 */ u32 pathNo;
    /* 0x04 */ float moveSpeed;     /* MOVE_SPPED m/sec; converted to units per second */
    /* 0x08 */ float launchSpeed;   /* LAUNCH_SPD m/sec; converted to units per second */
    /* 0x0C */ float launchAngle;   /* LAUNCH_ANG deg; converted to radians */
    /* 0x10 */ float noControlTime; /* LAUNCH_NO_CTRL_TIME sec */
};
CHECK_SIZEOF(CoasterParams, 0x14);

class Coaster : public Gadget {
  public:
    /* The values of m_state (names inferred). A ride that arrives leads to STATE_AT_END, and one
     * that went backwards to STATE_AT_START; in a stage whose settings say oneWay the gadget
     * finishes instead. */
    enum State {
        STATE_AT_START = 0, /* waits; the next ride goes forwards */
        STATE_RIDDEN = 1,   /* moves along the path and keeps the character hanging on it */
        STATE_EMPTY = 2,    /* moves on alone after a LeaveCommand */
        STATE_AT_END = 3    /* waits; the next ride goes backwards */
    };

    /* The numbers of the sounds in COASTER.BIN, with their names in that file. */
    enum Sound { SOUND_START = 0, SOUND_STOP = 1, SOUND_LOOP = 2 };

    Coaster(Task *parent, SetAdapter *owner);
    virtual ~Coaster();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);
    virtual bool IsFinished();

    /* The first hook of the set-object type. The North American Xbox release names it in its check
     * (0x1E78D0). */
    static void Initialize();
    /* The second hook: clears the pointer to the row (name inferred from Initialize). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the parameters and flags from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the matrix, the target at the character info and the collision sphere at
     * m_hangPosition (name inferred). */
    void UpdateModelMatrix();
    /* Builds the matrices of the model and of the player from the rotation and the roll, and the
     * place of the player's hands (name inferred). */
    void BuildMatrices();
    /* Creates the path control for the parameter's path and places the character info at its
     * start (name inferred). */
    void SetupPath();
    /* Sends the carried character the command to follow the ride (name inferred). */
    void SendCommand(boost::shared_ptr<CharInfo> hit);
    /* The callbacks (names inferred). */
    void OnCameraUpdate(CameraUpdateEventArgs &args);
    void OnCommand(CharCommand &command);
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<SonicteamUSA::System::PathCtrl> m_path;
    /* 0x38 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x40 */ boost::shared_ptr<Target> m_target;
    /* 0x48 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x50 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x58 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x60 */ State m_state;
    /* 0x64 */ CoasterParams m_params;
    /* 0x78 */ PathDirection m_direction; /* of the ride */
    /* The rotation angles of the path, set from GetRotation and by the path move. */
    /* 0x7C */ Angle3 m_rotation;
    /* 0x88 */ Matrix34 m_matrix; /* of the model */
    /* The same, but turned to face the direction of the ride: half a turn about y when the coaster
     * goes backwards. */
    /* 0xB8 */ Matrix34 m_riderMatrix;
    /* The place of the player's hands, where the collision sphere is as well, and the angles of
     * m_riderMatrix. The TouchHangCommand points at both. */
    /* 0xE8 */ Vector3 m_hangPosition;
    /* 0xF4 */ Angle3 m_hangAngles;
    /* 0x100 */ float m_roll;  /* an angle about the z axis that returns to 0 (inferred) */
    /* 0x104 */ float m_timer; /* set to 0.4 when a ride starts and counted down (inferred) */
    /* 0x108 */ AudioLoopHandle m_sound;
    /* 0x124 */ bool m_fading; /* set by an owner flag; fades the model in over 0.6 s (inferred) */
    /* 0x128 */ float m_fadeTime;
    /* 0x12C */ boost::shared_ptr<CameraModeUser> m_camera;
    /* 0x134 */ u32 field_0x134; /* not accessed here; the object is 0x138 bytes */
};
CHECK_SIZEOF(Coaster, 0x138);

/* The path numbers of each stage with a coaster (names inferred). */
static const s32 s_horrorCastlePaths[4] = {0x1E, 0x1F, 0x20, 0x21};
static const s32 s_spacePaths[3] = {1, 2, 7};
static const s32 s_arkRuins2Paths[5] = {1, 2, 3, 4, 5};
static const s32 s_gunsBasePaths[3] = {0x1E, 0x1F, 0x20};
static const s32 s_circusPaths[2] = {5, 6};

/* The settings of the stages with a coaster (name inferred). */
static const CoasterStage s_stages[5] = {
    {Stage::HorrorCastle, -30.0f, 4, s_horrorCastlePaths, true, true, false, true, false, 20.0f,
     100.0f, 10.0f, 2.0f, 0},
    {Stage::Circus, -23.0f, 2, s_circusPaths, false, true, true, true, false, 10.0f, 110.0f, 20.0f,
     2.0f, 0},
    {Stage::Space, -19.0f, 3, s_spacePaths, false, true, false, true, true, 0.0f, 60.0f, -10.0f,
     0.5f, "A10503COASTER_BRK.DFF"},
    {Stage::ARKRuins2, -19.0f, 5, s_arkRuins2Paths, false, true, false, true, true, -20.0f, 50.0f,
     5.0f, 0.3f, "A10603COASTER_BRK.DFF"},
    {Stage::GunsBase, -30.0f, 3, s_gunsBasePaths, false, true, true, true, true, 10.0f, 80.0f,
     10.0f, 2.0f, 0},
};

const char *Coaster::s_name = "Coaster";

/* Construction assumes a live owner and successful creation of the camera, character info, command
 * unit, model, collision object and GadgetCharCollision. The three callbacks must not outlive this
 * object. */
Coaster::Coaster(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_state(STATE_AT_START), m_direction(PATH_DIRECTION_FORWARD) {
    m_name = s_name;
    m_camera = CreateCameraModeUser(0, 0);
    m_camera->m_updateCallback =
        CameraUpdateCallback(boost::bind(&Coaster::OnCameraUpdate, this, _1));

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_COASTER, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_rotateOrder = ROTATE_ORDER_YXZ;
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Coaster::OnCommand, this, _1));
    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "COASTER.BIN");
    m_model->CreateModel(0, m_fading);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));
    SetupPath();
    BuildMatrices();

    {
        boost::shared_ptr<CharaColliBase> colli =
            CharaColliManagerSingleton::Instance()->CreateSphere(m_hangPosition, s_colliRadius,
                                                                 0x100, CULLING_GROUP_TRIGGER, 0,
                                                                 g_noOwner, g_zeroVector);

        m_charCollision = CreateGadgetCharCollision(colli);
        m_charCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&Coaster::OnCollision, this, _1));
    }
    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo), Target::Status::LookAt);
    UpdateModelMatrix();

    m_particleCtrl = CreateGadgetParticleCtrl();

    WeakGadgetParticleCtrl weakParticleCtrl;
    weakParticleCtrl.ptr = m_particleCtrl;
    m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
}

Coaster::~Coaster() {
    StageCameraSystem::Instance()->ClearExternalBaseCamera(m_camera);
    m_sound.Stop();
}

/* Loads the model and selects the matching stage row. With no match the selection is unchanged. */
void Coaster::Initialize() {
    RequestResource("COASTER.BIN", REQUEST_BIN);

    Stage::Id stage = g_gameState.currentStage.stage;

    for (int i = 0; i < 5; i++) {
        if (stage == s_stages[i].stage) {
            s_stage = &s_stages[i];
            break;
        }
    }
}

void Coaster::Finalize() {
    s_stage = 0;
}

void Coaster::Create(SetAdapter *owner) {
    new Coaster(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void Coaster::UpdateBody(float dt) {
    if (!m_path) {
        return;
    }
    if (!m_path->IsValid()) {
        return;
    }

    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

    if (!character) {
        return;
    }

    if (m_fading) {
        m_fadeTime += dt;
        if (m_fadeTime > 0.6f) {
            m_model->ResetOpacity();
            m_fading = false;
        } else {
            m_model->SetOpacity(m_fadeTime / 0.6f);
        }
    }

    if (!IsZero(m_roll)) {
        m_roll = AdjustAngle(0.0f, m_roll, DegreesToRadians(240.0f * dt));

        /* The roll stays within 90 degrees to either side. */
        m_roll = Clamp(m_roll, DegreesToRadians(-90.0f), DegreesToRadians(90.0f));
    }

    switch (m_state) {
    case STATE_AT_START:
    case STATE_AT_END: {
        /* Waiting: stays at the path's current position. */
        m_charInfo->m_position = m_path->GetPosition();
        m_rotation = m_path.get()->GetRotation(true, PATH_DIRECTION_FORWARD);
        BuildMatrices();
        break;
    }

    case STATE_RIDDEN: {
        bool arrived = PathManager::Instance()->AdvanceAlongPath(
            m_path.get(), m_params.moveSpeed * dt, m_direction, &m_charInfo->m_position,
            &m_rotation, true);

        BuildMatrices();
        if (arrived) {
            StageCameraSystem::Instance()->ClearExternalBaseCamera(m_camera);

            Vector3 launch;

            launch.Set(0.0f, 0.0f, -1.0f);

            float pitch = m_params.launchAngle;
            float angle = m_rotation.y;

            if (m_direction == PATH_DIRECTION_BACKWARD) {
                angle += DegreesToRadians(180.0f);
            }

            launch = RotateX(launch, pitch);
            launch = RotateY(launch, angle);
            launch *= m_params.launchSpeed;

            character->ReceiveCommand(new Player::IgnoreInputCommand(
                Player::IgnoreInputCommand::KIND_INPUT, m_params.noControlTime));
            character->ReceiveCommand(new ClrVelocityCommand(4));
            character->ReceiveCommand(new SetPositionCommand(m_hangPosition, 4));
            character->ReceiveCommand(new SetVelocityCommand(launch, 4));
            character->ReceiveCommand(new Player::LaunchCommand(0, 4));

            if (m_particleCtrl) {
                m_particleCtrl->Stop();
            }

            GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(
                static_cast<GadgetBuilder::GadgetData *>(
                    ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "COASTER.BIN")),
                SOUND_STOP);

            if (soundInfo) {
                AudioManager::Instance()->Play(soundInfo->soundId, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
            m_sound.Stop();

            if (!s_stage->oneWay) {
                if (m_direction == PATH_DIRECTION_FORWARD) {
                    m_state = STATE_AT_END;
                } else {
                    m_state = STATE_AT_START;
                }
                m_charCollision->EnableCollisionCallbacks();
                m_charCollision->DisableCollisionCallbacks(0.4f);
                if (s_stage->hasMotion) {
                    m_model->ReleaseAllMotions();
                }
            } else {
                m_model->DisableAllCollisionSettings();
                m_model->Hide();
                if (s_stage->effectFile) {
                    EffectCrash3DRParams effect(m_charInfo, 0);

                    effect.clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
                        RESOURCE_STAGE_GADGET, s_stage->effectFile));
                    effect.groundY = m_charInfo->m_position.y;
                    effect.speed = 1.0f;
                    effect.bounce = 0;
                    effect.playsEffects = 1;
                    SetEffectCrash3D_R(&effect);
                }
                m_owner->DeactivateUntilOutOfRange();
                Finish();
                return;
            }
        } else {
            if (m_timer > 0.0f) {
                m_timer -= dt;
            }
            SendCommand(character);
        }
        break;
    }

    case STATE_EMPTY: {
        bool arrived = PathManager::Instance()->AdvanceAlongPath(
            m_path.get(), m_params.moveSpeed * dt, m_direction, &m_charInfo->m_position,
            &m_rotation, s_stage->blendRotation);

        BuildMatrices();
        if (arrived) {
            if (m_particleCtrl) {
                m_particleCtrl->Stop();
            }

            GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(
                static_cast<GadgetBuilder::GadgetData *>(
                    ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "COASTER.BIN")),
                SOUND_STOP);

            if (soundInfo) {
                AudioManager::Instance()->Play(soundInfo->soundId, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
            m_sound.Stop();

            if (!s_stage->oneWay) {
                m_charCollision->EnableCollisionCallbacks();
                if (s_stage->hasMotion) {
                    m_model->ReleaseAllMotions();
                }
                if (m_direction == PATH_DIRECTION_FORWARD) {
                    m_state = STATE_AT_END;
                } else {
                    m_state = STATE_AT_START;
                }
            } else {
                m_model->DisableAllCollisionSettings();
                m_model->Hide();
                if (s_stage->effectFile) {
                    EffectCrash3DRParams effect(m_charInfo, 0);

                    effect.clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
                        RESOURCE_STAGE_GADGET, s_stage->effectFile));
                    effect.groundY = m_charInfo->m_position.y;
                    effect.speed = 1.0f;
                    effect.bounce = 0;
                    effect.playsEffects = 1;
                    SetEffectCrash3D_R(&effect);
                }
                m_owner->DeactivateUntilOutOfRange();
                Finish();
                return;
            }
        }
        break;
    }
    }

    UpdateModelMatrix();
    m_model->Update(dt);
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
    if (m_charCollision) {
        m_charCollision->Update(dt);
        m_charCollision->m_colli->SetPosition(m_hangPosition);
    }
}

void Coaster::ResetFromOwner(SetAdapter *owner) {
    CoasterParams previous = m_params;

    ReadOwner(owner);
    if (previous.pathNo != m_params.pathNo) {
        m_state = STATE_AT_START;
        SetupPath();
        m_charCollision->EnableCollisionCallbacks();
    }
    BuildMatrices();
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
    if (m_charCollision) {
        m_charCollision->DrawDebug();
    }

    /* Draws a debug line from the position along the launch direction (behaviour inferred). */
    Vector3 direction(0.0f, 0.0f, -1.0f);
    Angle3 angles = m_charInfo->m_rotation;

    angles.x = m_params.launchAngle;
    direction = RotateX(direction, angles.x);
    direction = RotateY(direction, angles.y);
    direction *= 50.0f;
    Line segment(m_hangPosition, m_hangPosition + direction);

    DrawDebugLine(segment, g_colorGreen);
}

bool Coaster::IsFinished() {
    if (m_owner) {
        if (m_owner->MustFinish()) {
            Finish();
            return true;
        }

        if (m_state == STATE_EMPTY || m_state == STATE_AT_END) {
            boost::shared_ptr<CharInfo> character =
                PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

            if (character) {
                Vector3 distance = character->m_position - m_charInfo->m_position;
                if (distance.Length() > m_owner->GetRangeWithMargin()) {
                    Finish();
                    return true;
                }
            }
        } else if (m_state == STATE_AT_START) {
            if (m_owner->IsOutOfRange()) {
                Finish();
                return true;
            }
        }
    }

    return false;
}

void Coaster::ReadOwner(SetAdapter *owner) {
    owner->GetParams(&m_params, sizeof(m_params));

    u32 ownerFlags;

    owner->GetInitialFlags(&ownerFlags);
    if (ownerFlags & SetAdapter::FLAG_TYPE_SPECIFIC) {
        m_fading = true;
        m_fadeTime = 0.0f;
    } else {
        m_fading = false;
        m_fadeTime = 0.0f;
    }

    if (m_params.pathNo >= s_stage->pathCount) {
        m_params.pathNo = s_stage->pathCount - 1;
        owner->SetParams(&m_params, sizeof(m_params));
    }

    m_params.moveSpeed = MetersToUnits(m_params.moveSpeed);
    m_params.launchSpeed = MetersToUnits(m_params.launchSpeed);
    m_params.launchAngle = DegreesToRadians(m_params.launchAngle);
}

void Coaster::SetupPath() {
    m_path.reset();
    m_path = boost::shared_ptr<SonicteamUSA::System::PathCtrl>(new SonicteamUSA::System::PathCtrl);
    if (!PathManager::Instance()->SelectPathByNumber(m_path.get(),
                                                     s_stage->paths[m_params.pathNo])) {
        m_path.reset();
    }

    m_direction = PATH_DIRECTION_FORWARD;
    m_roll = 0.0f;
    if (m_path) {
        m_path->MoveToStart();

        m_charInfo->m_position = m_path->GetPosition();
        m_rotation = m_path.get()->GetRotation(true, PATH_DIRECTION_FORWARD);
    }
    if (s_stage->hasMotion) {
        m_model->ReleaseAllMotions();
    }
}

void Coaster::BuildMatrices() {
    m_matrix = g_identityMatrix;
    m_matrix.RotateZ(m_rotation.z);
    m_matrix.RotateX(m_rotation.x);
    m_matrix.RotateY(m_rotation.y);
    if (s_stage->yawOnly) {
        Angle3 angles;
        GetRotZXY(&angles, &m_matrix);
        m_matrix = g_identityMatrix;
        m_matrix.RotateY(angles.y);
    }

    m_riderMatrix = m_matrix;
    if (m_direction == PATH_DIRECTION_BACKWARD) {
        m_riderMatrix.RotateY(DegreesToRadians(180.0f));
    }

    if (!IsZero(m_roll)) {
        Vector3 axis(0.0f, 0.0f, 1.0f);
        axis = m_matrix * axis;
        Matrix34 rotation;
        SetAxisAngleMatrix(&rotation, axis, m_roll);
        m_matrix = rotation * m_matrix;
        m_riderMatrix = rotation * m_riderMatrix;
    }

    GetRotYXZ(&m_charInfo->m_rotation, &m_matrix);

    Matrix34 translation = g_identityMatrix;
    translation.Translate(m_charInfo->m_position);
    m_matrix = translation * m_matrix;
    m_riderMatrix = translation * m_riderMatrix;

    Vector3 origin(0.0f, s_stage->hangHeight, 0.0f);
    m_hangPosition = m_matrix * origin;
}

void Coaster::UpdateModelMatrix() {
    m_model->SetMatrix(&m_matrix);
    m_target->SetPosition(m_charInfo->m_position);
    if (m_charCollision) {
        m_charCollision->m_colli->SetPosition(m_hangPosition);
    }
}

void Coaster::OnCameraUpdate(CameraUpdateEventArgs &args) {
    Matrix34 matrix = g_identityMatrix;
    matrix.RotateZ(m_rotation.z);
    matrix.RotateX(m_rotation.x);
    matrix.RotateY(m_rotation.y);
    if (s_stage->yawOnly) {
        Angle3 angles;
        GetRotZXY(&angles, &matrix);
        matrix = g_identityMatrix;
        matrix.RotateY(angles.y);
    }
    if (m_direction == PATH_DIRECTION_BACKWARD) {
        matrix.RotateY(DegreesToRadians(180.0f));
    }

    Vector3 eye(0.0f, s_stage->hangHeight, 0.0f);
    eye += Vector3(0.0f, s_stage->cameraOffsetY, s_stage->cameraOffsetZ);

    eye = matrix * eye + m_charInfo->m_position;

    Vector3 look(0.0f, s_stage->hangHeight, 0.0f);
    look.y += s_stage->lookOffsetY;
    look = matrix * look + m_charInfo->m_position;
    m_camera.get()->m_view.SetPoints(eye, look);

    Vector3 up(0.0f, 1.0f, 0.0f);
    up = matrix * up;
    m_camera.get()->m_view.SetUp(up);
}

void Coaster::SendCommand(boost::shared_ptr<CharInfo> hit) {
    GetRotZXY(&m_hangAngles, &m_riderMatrix);
    hit->ReceiveCommand(new Player::TouchHangCommand(
        boost::weak_ptr<CharInfo>(m_charInfo), &m_hangPosition, &m_hangAngles,
        Player::TouchHangCommand::HANG_CAN_JUMP | Player::TouchHangCommand::HANG_CAN_USE_WEAPON,
        4));
}

void Coaster::OnCollision(ColliDetectArgs &args) {
    if (m_state == STATE_AT_START || m_state == STATE_AT_END) {
        if (IsTouchedByPlayerCharacter(args.m_hits)) {
            boost::shared_ptr<CharInfo> character =
                PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

            if (character) {
                SendCommand(character);
            }
        }
    }
}

void Coaster::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_RIDE:
        if (m_state == STATE_AT_START || m_state == STATE_AT_END) {
            m_charCollision->DisableCollisionCallbacks();
            if (s_stage->hasMotion) {
                m_model->SetupMotion(0);
                m_model->EnableMotionLoop(0);
                m_model->RequestMotion(0);
            }

            if (m_state == STATE_AT_START) {
                m_direction = PATH_DIRECTION_FORWARD;
                if (m_particleCtrl) {
                    m_particleCtrl->PlayRefExternal(1);
                }
            } else {
                m_direction = PATH_DIRECTION_BACKWARD;
                if (m_particleCtrl) {
                    m_particleCtrl->PlayRefExternal(2);
                }
            }
            m_timer = 0.4f;

            {
                CameraAdjustParam params(s_stage->cameraAdjustTime);

                StageCameraSystem::Instance()->SetExternalBaseCamera(
                    m_camera, PJSCamera::Adjust::LinerLocal, &params, 0,
                    PJSCamera::StageBaseCamera::EXTERNAL_FLAG_NO_UTILITY);
            }

            GadgetBuilder::GadgetData *gadgetData = static_cast<GadgetBuilder::GadgetData *>(
                ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "COASTER.BIN"));
            GadgetBuilder::SoundInfo *soundInfo =
                GadgetBuilder::FindSoundInfo(gadgetData, SOUND_START);

            if (soundInfo) {
                AudioManager::Instance()->Play(soundInfo->soundId, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }

            soundInfo = GadgetBuilder::FindSoundInfo(gadgetData, SOUND_LOOP);
            if (soundInfo) {
                m_sound = PlayLoopFollowing(soundInfo->soundId, &m_charInfo->m_position, this);
            }
            m_state = STATE_RIDDEN;
        }
        break;

    case CharCommand::TYPE_LEAVE:
        StageCameraSystem::Instance()->ClearExternalBaseCamera(m_camera);
        m_state = STATE_EMPTY;
        break;

    case CharCommand::TYPE_ACCELERATE_INPUT: {
        /* The original still checks the pointer for null at USA (GUPE8P) 0x801314F0, after testing
         * canSwing and the timer. */
        AccelerateInputCommand *accelerate = static_cast<AccelerateInputCommand *>(&command);

        if (s_stage->canSwing && m_timer <= 0.0f && accelerate) {
            /* Apply the scaled frame time before calling the vector length function. */
            float strength = 540.0f;

            strength *= g_gameState.frameTime.playFrameTime;
            strength *= accelerate->m_input.Length();

            Matrix34 matrix = g_identityMatrix;
            matrix.RotateZ(m_rotation.z);
            matrix.RotateX(m_rotation.x);
            matrix.RotateY(m_rotation.y);
            if (s_stage->yawOnly) {
                Angle3 angles;
                GetRotZXY(&angles, &matrix);
                matrix = g_identityMatrix;
                matrix.RotateY(angles.y);
            }
            matrix.Invert();

            Vector3 direction = matrix * accelerate->m_input;
            direction.y = 0.0f;
            direction.Normalize();

            float side = 0.0f;
            float limit = std::cos(DegreesToRadians(60.0f));

            if (std::fabs(direction.x) > limit) {
                side = direction.x;
            }
            m_roll += DegreesToRadians(strength * side);
        }
        break;
    }
    }

    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "PATH_NO", 0, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "MOVE_SPPED m/sec", 0, 0, 0, 50.0f, 0.01f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "LAUNCH_SPD m/sec", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "LAUNCH_ANG deg", 0, 0, 0, 0.0f, -90.0f, 90.0f, GetParamName, 0},
    {PARAM_SINGLE, "LAUNCH_NO_CTRL_TIME sec", 0, 0, 0, 0.0f, 0.0f, 100.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_coasterGadgetTypeInfo = {
    "Coaster", Coaster::Initialize, Coaster::Finalize, Coaster::Create, 0, 0, 0xC88, 1, 0,
    10,        s_paramInfo,
};
