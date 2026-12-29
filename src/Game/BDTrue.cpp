/* BDTrue::BDTrue (class name from RTTI): a gadget, in the namespace BDTrue, that shows the
 * BDTRUE.BIN model at the owner's position, turned every frame about the y axis by the y angle of
 * the camera's view. File name inferred from the class. Method names marked "(name inferred)" are
 * not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/CameraManager.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/ResourceRequest.h"
#include "Game/TaskManager.h"
#include "layout_check.h"

using SonicteamUSA::System::Camera::CameraManager;

static const char *s_modelFile = "BDTRUE.BIN";

namespace BDTrue {

class BDTrue : public Gadget {
  public:
    /* m_state values (names inferred): STATE_START after construction or a reset, STATE_RUN while
     * active, STATE_END never set here (present in the original compare tree). */
    enum State { STATE_START, STATE_RUN, STATE_END };

    BDTrue(Task *parent, SetAdapter *owner);
    virtual ~BDTrue();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests BDTRUE.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's translation, turned by the y angle of the camera's
     * view (name inferred). */
    void UpdateModelMatrix();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x48 */ State m_state; /* STATE_START until first update after construction or a reset */
    /* 0x4C */ u32 field_0x4C;
};
CHECK_SIZEOF(BDTrue, 0x50);

const char *BDTrue::s_name = "BDTrue";

BDTrue::BDTrue(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BD_TRUE, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(0, 0);
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();
    m_model->RequestMotion(0, 1);
    if (m_model.get() != 0) {
        m_particleCtrl = CreateGadgetParticleCtrl();

        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->PlayRefExternal(-1);
    }
    UpdateModelMatrix();
}

BDTrue::~BDTrue() {}

void BDTrue::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }

    /* The original's compare tree needs the labels STATE_RUN and STATE_END beside STATE_START
     * (other label sets compile differently); STATE_RUN and STATE_END do nothing here. */
    switch (m_state) {
    case STATE_START:
        m_state = STATE_RUN;
        break;
    case STATE_RUN:
    case STATE_END:
        break;
    }

    UpdateModelMatrix();
}

void BDTrue::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    if (m_model.get() != 0) {
        m_model->UpdateMotion();
    }
}

void BDTrue::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_state = STATE_START;
}

void BDTrue::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Angle3 angles = CameraManager::Instance()->GetAngles(0);
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(angles.y);
        m_model->SetMatrix(&matrix);
    }
}

} // namespace BDTrue

void BDTrue::BDTrue::Initialize() {
    RequestResource(s_modelFile, REQUEST_BIN);
}

void BDTrue::BDTrue::Finalize() {}

void BDTrue::BDTrue::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new BDTrue(parent, owner);
}

GadgetTypeInfo g_bdTrueGadgetTypeInfo = {
    "BD True",
    BDTrue::BDTrue::Initialize,
    BDTrue::BDTrue::Finalize,
    BDTrue::BDTrue::Create,
    0,
    0,
    0x1B58,
    1,
    0,
    10,
    0,
};
