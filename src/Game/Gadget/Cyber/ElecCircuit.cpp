/* ElecCircuit (class name from RTTI): a door that opens once the switch of its com id is on
 * (behaviour inferred). CIRCUIT.BIN has the closed door as model 0 ("circuit", with the collision
 * "col") and the one that opens with a motion of its own as model 1 ("circuit2"). File name
 * inferred from the class. Method names marked "(name inferred)" are not original. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/TaskManager.h"
#include "layout_check.h"

class ElecCircuit : public Gadget {
  public:
    /* m_state values (names inferred from UpdateBody, ResetFromOwner and the models). Nothing
     * stores STATE_UNUSED_2, but the original switch has a case for it. */
    enum State { STATE_START = 0, STATE_CLOSED = 1, STATE_UNUSED_2 = 2, STATE_OPEN = 3 };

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
    /* 0x3C */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* 0x40 */ State m_state;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment (0x40 bytes in the PS2
 * release (SLUS-21261), allocation at 0x4B2238). */
CHECK_SIZEOF_GC(ElecCircuit, 0x48);
CHECK_SIZEOF_PS2(ElecCircuit, 0x40);

const char *ElecCircuit::s_name = "ElecCircuit";

ElecCircuit::ElecCircuit(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ELEC_CIRCUIT, CharInfo::CATEGORY_GADGET, "ElecCircuit");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "CIRCUIT.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", m_charInfo);
    CopyFromOwner(m_owner);
    m_state = STATE_START;
    UpdateModelMatrix();
}

ElecCircuit::~ElecCircuit() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void ElecCircuit::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = STATE_OPEN;
            m_model->DisableAllCollisionSettings();
            m_model->ReleaseAllMotions();
            m_model->DeleteAllModels();
            m_model->CreateModel(1, 0);
        } else {
            m_state = STATE_CLOSED;
        }
        break;
    case STATE_CLOSED:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = STATE_OPEN;
            m_model->DisableAllCollisionSettings();
            m_model->DeleteAllModels();
            m_model->CreateModel(1, 0);
            m_model->SetupMotion(0);
            m_model->RequestMotion(0);
        }
        break;
    case STATE_UNUSED_2:
    case STATE_OPEN:
        break;
    }

    UpdateModelMatrix();
}

void ElecCircuit::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    m_state = STATE_CLOSED;
    UpdateModelMatrix();
    if (m_model) {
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
    if (m_model) {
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
