/* RainEffect (class name from RTTI): a gadget with a collision box whose size the parameters
 * COLLI_WIDTH m, COLLI_HEIGHT m and COLLI_DEPTH m give. The collision object is tested against a
 * sphere of radius 0 at the camera's position (the eye of camera unit 0's view). On contact the
 * gadget starts the model RAINEFFECT.BIN and SE_Z3062_WIND1. During contact it places the model in
 * front of the camera and chooses another sound when a timer set to 3 to 6 seconds drops below
 * zero. When contact ends it stops the model and SE_Z3062_WIND1 (behaviour inferred). File name
 * inferred from the class. Method names marked "(name inferred)" are provisional. Deferred inlining
 * emits the functions in reverse definition order. */
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Camera/PJSCameraSystem.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Math/Random.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include "layout_check.h"

using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraScreenManager;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The sounds that the gadget plays at random while the collision object touches the camera's
 * position. */
static const u16 s_sounds[2] = {SE_Z3064_THUNDER1, SE_Z3065_THUNDER2};

/* The gadget parameters in the order of the descriptor's table below. ReadOwner converts the three
 * sizes from metres to the game's units and halves them after reading them, so from then on they
 * hold the half extents of the box. */
struct RainEffectParams {
    /* 0x0 */ float width;  /* COLLI_WIDTH m */
    /* 0x4 */ float height; /* COLLI_HEIGHT m */
    /* 0x8 */ float depth;  /* COLLI_DEPTH m */
};
CHECK_SIZEOF(RainEffectParams, 0xC);

class RainEffect : public Gadget {
  public:
    /* The values of m_state (names inferred): whether the collision object touches the camera's
     * position. */
    enum State { STATE_OFF = 0, STATE_RAINING = 1 };

    RainEffect(Task *parent, SetAdapter *owner);
    virtual ~RainEffect();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget below the second task of PJSCameraSystem, which updates the camera manager
     * before it (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests RAINEFFECT.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads position, rotation and parameters from the owner; the box size is turned into half
     * extents (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Gives the collision object the gadget's position, rotation and half extents (name
     * inferred). */
    void UpdateColli();
    /* Places the model in front of the camera (name inferred). */
    void UpdateModelMatrix();

    static const char *s_name;

    /* 0x30 */ Vector3 m_position;
    /* 0x3C */ Angle3 m_rotation;
    /* 0x48 */ boost::shared_ptr<CharaColliBase> m_colli;
    /* 0x50 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* The names of the members below are inferred. */
    /* 0x58 */ State m_state;
    /* 0x5C */ RainEffectParams m_params;
    /* 0x68 */ float m_timer; /* seconds until the next sound (inferred) */
    /* 0x6C */ AudioLoopHandle m_sound;
};
CHECK_SIZEOF_GC(RainEffect, 0x88);
CHECK_SIZEOF_PS2(RainEffect, 0xA0);

const char *RainEffect::s_name = "RainEffect";

/* The owner must provide the pose and parameters. The model is used immediately and the collision
 * object must be live when ResetFromOwner updates it. */
RainEffect::RainEffect(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_state(STATE_OFF) {
    m_name = s_name;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "RAINEFFECT.BIN");
    m_model->CreateModel(0, 0);
    m_model->Hide();
    ReadOwner(owner);

    Vector3 halfExtents(m_params.width, m_params.height, m_params.depth);

    m_colli = CharaColliManagerSingleton::Instance()->CreateBox(
        m_position, halfExtents, m_rotation, ROTATE_ORDER_XYZ, 0, CULLING_GROUP_AREA, 0, g_noOwner,
        g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
}

RainEffect::~RainEffect() {
    m_sound.Stop();
}

void RainEffect::Initialize() {
    RequestResource("RAINEFFECT.BIN", REQUEST_BIN);
}

void RainEffect::Finalize() {}

void RainEffect::Create(SetAdapter *owner) {
    new RainEffect(PJSCamera::PJSCameraSystem::Instance()->m_postTask, owner);
}

void RainEffect::UpdateBody(float dt) {
    Sphere sphere(&CameraManager::Instance()->GetEye(0), 0.0f);

    if (CharaColliManagerSingleton::Instance()->IsHit(&sphere, m_colli, 0)) {
        if (m_state == STATE_OFF) {
            m_model->Show();
            m_sound = PlayLoop(SE_Z3062_WIND1, this);
            m_timer = RandomRange(3.0f, 6.0f);
            m_state = STATE_RAINING;
        } else {
            m_timer -= dt;

            if (m_timer < 0.0f) {
                /* The original uses the index unchecked. The original's RandomInt(2) can return 2
                 * when its float rounds to 1, reading past the two sound IDs. */
                AudioManager::Instance()->Play(s_sounds[RandomInt(2)], 0, 0);
                m_timer = RandomRange(3.0f, 6.0f);
            }
        }
    } else if (m_state == STATE_RAINING) {
        m_model->Hide();
        m_sound.Stop();
        m_state = STATE_OFF;
    }

    if (m_state == STATE_RAINING) {
        UpdateModelMatrix();
    }

    m_model->Update(dt);
}

void RainEffect::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateColli();
    UpdateModelMatrix();
    m_colli->DrawDebug();
    m_model->UpdateMotion();
}

void RainEffect::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_position);
    owner->GetRotation(&m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_params.width = 0.5f * MetersToUnits(m_params.width);
    m_params.height = 0.5f * MetersToUnits(m_params.height);
    m_params.depth = 0.5f * MetersToUnits(m_params.depth);
}

void RainEffect::UpdateColli() {
    m_colli->SetPosition(m_position);
    m_colli->SetRotation(m_rotation);
    m_colli->SetSize(m_params.width, m_params.height, m_params.depth, -2);
}

void RainEffect::UpdateModelMatrix() {
    /* The camera manager must be initialized: the matrix and the look point are read from its unit
     * 0. The model takes that matrix with its translation offset by 1.1 times the direction to the
     * look point (normalized, or zero if too short). Each of the first two axes is scaled by twice
     * the corresponding component of the RenderWare camera's view window times the distance. That
     * camera must be live (behaviour inferred). */
    float distance = 1.1f;
    Matrix34 matrix;
    Vector3 matrixPosition;

    matrix = CameraManager::Instance()->GetMatrix(0);
    GetTranslation(&matrixPosition, &matrix);
    Vector3 direction = CameraManager::Instance()->GetLook(0) - matrixPosition;
    direction.Normalize();
    direction *= distance;
    const Vector3 &modelPosition = matrixPosition + direction;
    SetTranslation(&matrix, modelPosition);

    RwCamera *camera = CameraScreenManager::Instance()->m_camera;

    matrix.Scale(2.0f * (camera->viewWindow.x * distance), 2.0f * (camera->viewWindow.y * distance),
                 1.0f);
    m_model->SetMatrix(&matrix);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "COLLI_WIDTH m", 0, 0, 0, 20.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "COLLI_HEIGHT m", 0, 0, 0, 20.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "COLLI_DEPTH m", 0, 0, 0, 20.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_rainEffectGadgetTypeInfo = {
    "RainEffect",
    RainEffect::Initialize,
    RainEffect::Finalize,
    RainEffect::Create,
    0,
    0,
    0x106D,
    1,
    0,
    10,
    s_paramInfo,
};
