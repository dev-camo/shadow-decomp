/* ElecSmallPillar (class name from RTTI): a static gadget of the electric circuit area that shows
 * the SMALLPILLAR.BIN model at the owner's position and rotation. File name inferred from the
 * class. Method names marked "(name inferred)" are not original. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/TaskManager.h"
#include "layout_check.h"

class ElecSmallPillar : public Gadget {
  public:
    ElecSmallPillar(Task *parent, SetAdapter *owner);
    virtual ~ElecSmallPillar();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize loads "SMALLPILLAR.BIN"; Finalize does
     * nothing. */
    static void Initialize();
    static void Finalize();
    /* Creates the pillar under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's translation and rotation (name inferred). */
    void UpdateModelMatrix();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ GadgetModelInfo *m_model;
    /* 0x3C */ u32 field_0x3C;
};
CHECK_SIZEOF(ElecSmallPillar, 0x40);

const char *ElecSmallPillar::s_name = "ElecSmallPillar";

ElecSmallPillar::ElecSmallPillar(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ELEC_CIRCUIT, CharInfo::CATEGORY_GADGET,
                                      "ElecSmallPillar");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "SMALLPILLAR.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", m_charInfo);
    CopyFromOwner(m_owner);
    UpdateModelMatrix();
}

ElecSmallPillar::~ElecSmallPillar() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void ElecSmallPillar::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
    UpdateModelMatrix();
}

void ElecSmallPillar::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void ElecSmallPillar::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void ElecSmallPillar::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }
}

void ElecSmallPillar::Initialize() {
    RequestResource("SMALLPILLAR.BIN", REQUEST_BIN);
}

void ElecSmallPillar::Finalize() {}

void ElecSmallPillar::Create(SetAdapter *owner) {
    new ElecSmallPillar(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_elecSmallPillarGadgetTypeInfo = {
    "ELEC_SMALLPILLAR",
    ElecSmallPillar::Initialize,
    ElecSmallPillar::Finalize,
    ElecSmallPillar::Create,
    0,
    0,
    0x7E7,
    1,
    0,
    10,
    0,
};
