/* ElecWakka (class name from RTTI): a gadget of the electric circuit area that shows the WAKKA.BIN
 * model turning about its vertical axis by half a turn per unit of dt. File name inferred from the
 * class. Method names marked "(name inferred)" are not original. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/TaskManager.h"
#include "layout_check.h"

class ElecWakka : public Gadget {
  public:
    ElecWakka(Task *parent, SetAdapter *owner);
    virtual ~ElecWakka();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize loads "WAKKA.BIN"; Finalize does
     * nothing. */
    static void Initialize();
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's translation and y rotation (name inferred). */
    void UpdateModelMatrix();
    /* Turns the character info about its y axis by half a turn per unit of dt (name inferred). */
    void Rotate(float dt);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ GadgetModelInfo *m_model;
    /* 0x3C */ u32 field_0x3C;
};
CHECK_SIZEOF(ElecWakka, 0x40);

const char *ElecWakka::s_name = "ElecWakka";

ElecWakka::ElecWakka(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ELEC_CIRCUIT, CharInfo::CATEGORY_GADGET, "ElecWakka");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "WAKKA.BIN");
    m_model->CreateModel(0, 0);
    CopyFromOwner(m_owner);
    UpdateModelMatrix();
}

ElecWakka::~ElecWakka() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void ElecWakka::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
    Rotate(dt);
    UpdateModelMatrix();
}

void ElecWakka::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    if (m_model) {
        m_model->UpdateMotion();
    }
}

void ElecWakka::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void ElecWakka::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix(Matrix34::Translation(m_charInfo->m_position));
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void ElecWakka::Rotate(float dt) {
    float turns = 0.5f;

    m_charInfo->m_rotation.y += dt * (2.0f * g_pi * turns);
}

void ElecWakka::Initialize() {
    RequestResource("WAKKA.BIN", REQUEST_BIN);
}

void ElecWakka::Finalize() {}

void ElecWakka::Create(SetAdapter *owner) {
    new ElecWakka(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_elecWakkaGadgetTypeInfo = {
    "ELEC_WAKKA",
    ElecWakka::Initialize,
    ElecWakka::Finalize,
    ElecWakka::Create,
    0,
    0,
    0x7E5,
    1,
    0,
    10,
    0,
};
