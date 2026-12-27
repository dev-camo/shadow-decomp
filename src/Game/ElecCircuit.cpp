/* ElecCircuit (class name from RTTI): a gadget of the electric circuit puzzle that shows the
 * CIRCUIT.BIN model. File name inferred from the class. Method names marked "(name inferred)" are
 * not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/SwitchManager.h"
#include "Game/ResourceRequest.h"
#include "Game/TaskManager.h"
#include "layout_check.h"

class ElecCircuit : public Gadget {
  public:
    ElecCircuit(Task *parent, SetAdapter *owner);
    virtual ~ElecCircuit();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests CIRCUIT.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and com id into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's translation and rotation (name inferred). */
    void UpdateModelMatrix();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ GadgetModelInfo *m_model;
    /* 0x3C */ u8 m_comId;  /* the owner's com id (SetAdapter::GetComId) */
    /* 0x40 */ s32 m_state; /* 0 new, 1 after a reset from the owner, 3 switched (inferred) */
    /* 0x44 */ u32 field_0x44;
};
CHECK_SIZEOF(ElecCircuit, 0x48);

const char *ElecCircuit::s_name = "ElecCircuit";

ElecCircuit::ElecCircuit(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ELEC_CIRCUIT, CharInfo::CATEGORY_GADGET, "ElecCircuit");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "CIRCUIT.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", m_charInfo);
    CopyFromOwner(m_owner);
    m_state = 0;
    UpdateModelMatrix();
}

ElecCircuit::~ElecCircuit() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}

void ElecCircuit::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case 0:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = 3;
            m_model->DisableAllCollisionSettings();
            m_model->ReleaseAllMotions();
            m_model->DeleteAllModels();
            m_model->CreateModel(1, 0);
        } else {
            m_state = 1;
        }
        break;
    case 1:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = 3;
            m_model->DisableAllCollisionSettings();
            m_model->DeleteAllModels();
            m_model->CreateModel(1, 0);
            m_model->SetupMotion(0);
            m_model->RequestMotion(0);
        }
        break;
    case 2:
        /* Nothing in this file stores 2, but the original switch emits a case for it. */
        break;
    }

    UpdateModelMatrix();
}

void ElecCircuit::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    m_state = 1;
    UpdateModelMatrix();
    if (m_model != 0) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void ElecCircuit::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
}

void ElecCircuit::UpdateModelMatrix() {
    if (m_model != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void ElecCircuit::Initialize() {
    RequestResource("CIRCUIT.BIN", REQUEST_BIN);
}

void ElecCircuit::Finalize() {}

void ElecCircuit::Create(SetAdapter *owner) {
    new ElecCircuit(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_elecCircuitGadgetTypeInfo = {
    "ELEC_CIRCUIT",
    ElecCircuit::Initialize,
    ElecCircuit::Finalize,
    ElecCircuit::Create,
    0,
    0,
    0x7D0,
    1,
    0,
    10,
    0,
};
