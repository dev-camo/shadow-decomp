/* BackDrop (class name from RTTI): a gadget that shows the BACKDROP.BIN model rising at a fixed
 * speed from the owner's position and jumping back to it once it is a fixed distance above. File
 * name inferred from the class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/TaskManager.h"
#include "layout_check.h"

class BackDrop : public Gadget {
  public:
    BackDrop(Task *parent, SetAdapter *owner);
    virtual ~BackDrop();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests BACKDROP.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's translation and rotation (name inferred). */
    void UpdateModelMatrix();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
};
CHECK_SIZEOF(BackDrop, 0x40);

const char *BackDrop::s_name = "BackDrop";

/* The speed at which the backdrop rises, and the height above its owner's position from which it
 * jumps back there (names inferred). */
static const float s_riseSpeed = MetersToUnits(10.0f);
static const float s_riseLimit = MetersToUnits(40.0f);

BackDrop::BackDrop(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BACK_DROP, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "BACKDROP.BIN");
    m_model->CreateModel(0, 0);
}

BackDrop::~BackDrop() {}

void BackDrop::Initialize() {
    RequestResource("BACKDROP.BIN", REQUEST_BIN);
}

void BackDrop::Finalize() {}

void BackDrop::Create(SetAdapter *owner) {
    new BackDrop(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_backDropGadgetTypeInfo = {
    "BACKDROP", BackDrop::Initialize, BackDrop::Finalize, BackDrop::Create, 0, 0, 0x189C, 1, 0, 10,
    0,
};

void BackDrop::UpdateBody(float dt) {
    Vector3 ownerPosition;

    m_charInfo->m_position.y += s_riseSpeed * dt;
    m_owner->GetPosition(&ownerPosition);
    if (m_charInfo->m_position.y - ownerPosition.y > s_riseLimit) {
        m_charInfo->m_position.y = ownerPosition.y;
    }
    UpdateModelMatrix();
    m_model->Update(dt);
}

void BackDrop::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
}

void BackDrop::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void BackDrop::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    m_model->SetMatrix(&matrix);
}
