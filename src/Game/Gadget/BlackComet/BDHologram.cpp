/* BDHologram::BDHologram (class name from RTTI): a gadget, in the namespace BDHologram, that shows
 * the BDHOLOGRAM.BIN model at the owner's position. While the camera is farther from the gadget
 * than the parameter "distance" (compared on the ground plane), it requests a sound at the gadget
 * each frame (AudioManager::Play reuses the sound it finds for this gadget, if any); once the
 * camera is within that distance, it drops its particle control (m_particleCtrl), plays the voice
 * that the parameter "voice id" selects and another sound, and goes quiet (behaviour inferred).
 * File name inferred from the class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/MessageManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "layout_check.h"

using SonicteamUSA::System::Camera::CameraManager;

static const char *s_modelFile = "BDHOLOGRAM.BIN";

/* The gadget parameters in the order of the descriptor's table below. */
struct BDHologramParams {
    BDHologramParams(float distance_, s32 voiceId_) : distance(distance_), voiceId(voiceId_) {}

    /* 0x0 */ float distance; /* how close the camera must come to trigger the gadget */
    /* 0x4 */ s32 voiceId;
};
CHECK_SIZEOF(BDHologramParams, 0x8);

/* The default value of the parameter "distance". */
static const float s_defaultDistance = MetersToUnits(50.0f);

namespace BDHologram {

class BDHologram : public Gadget {
  public:
    /* m_state values (names inferred): STATE_START after construction or a reset, STATE_WAIT while
     * waiting for the camera to come within the trigger distance, STATE_TRIGGERED once
     * triggered. */
    enum State { STATE_START, STATE_WAIT, STATE_TRIGGERED };

    BDHologram(Task *parent, SetAdapter *owner);
    virtual ~BDHologram();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests BDHOLOGRAM.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and parameters into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's position, turned about the y axis by the character
     * info's rotation (name inferred). */
    void UpdateModelMatrix();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x48 */ State m_state; /* STATE_START until first update after construction or a reset */
    /* 0x4C */ BDHologramParams m_params;
    /* 0x54 */ u32 field_0x54; /* in the allocation size (0x58); no code here touches it */
};
CHECK_SIZEOF(BDHologram, 0x58);

const char *BDHologram::s_name = "BDHologram";

BDHologram::BDHologram(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_params(s_defaultDistance, 0) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BA_SWITCH, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(0, 0);
    if (m_model) {
        m_particleCtrl = CreateGadgetParticleCtrl();

        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }
    if (m_particleCtrl) {
        m_particleCtrl->PlayRefExternal(-1);
    }
    UpdateModelMatrix();
}

BDHologram::~BDHologram() {}

void BDHologram::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_WAIT;
        break;
    case STATE_WAIT: {
        float triggerDistanceSquared = m_params.distance * m_params.distance;

        const Vector3 &camera = CameraManager::Instance()->GetEye(0);
        Vector3 point = camera;
        Vector3 self = m_charInfo->m_position;
        self.y = 0.0f;
        point.y = 0.0f;
        const Vector3 &difference = point - self;

        if (difference.LengthSquared() < triggerDistanceSquared) {
            if (m_particleCtrl) {
                m_particleCtrl.reset();
            }
            m_state = STATE_TRIGGERED;

            int branch = GetMessageBranch(MissionManager::Instance()->m_selected);
            if (branch != -1) {
                MessageManager::Instance()->EntryMessage(m_params.voiceId, branch, 0, 0);
            }
            AudioManager::Instance()->Play(SE_Z9065_HOLOGRAM2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        } else {
            AudioManager::Instance()->Play(SE_Z9064_HOLOGRAM1_LP, &m_charInfo->m_position, this,
                                           SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
        }
        break;
    }
    case STATE_TRIGGERED:
        break;
    }
}

void BDHologram::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
}

void BDHologram::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_START;
}

void BDHologram::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

} // namespace BDHologram

void BDHologram::BDHologram::Initialize() {
    RequestResource(s_modelFile, REQUEST_BIN);
}

void BDHologram::BDHologram::Finalize() {}

void BDHologram::BDHologram::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new BDHologram(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "distance", 0, 0, 0, s_defaultDistance, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "voice id", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_bdHologramGadgetTypeInfo = {
    "BD Hologram",
    BDHologram::BDHologram::Initialize,
    BDHologram::BDHologram::Finalize,
    BDHologram::BDHologram::Create,
    0,
    0,
    0x1903,
    1,
    0,
    10,
    s_paramInfo,
};
