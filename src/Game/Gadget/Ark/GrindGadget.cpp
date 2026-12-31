/* GrindGadget (class name from RTTI): a gadget that shows the GRINDGADGET.BIN model and, from the
 * first update, sets up a PathCtrl for its character info with one of two PTB files that the gadget
 * type's initialize hook (Initialize) selects by the stage (behaviour inferred). File name inferred
 * from the class. Method names marked "(name inferred)" are not original. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Path/PathCtrl.h"
#include "Game/System/BitSet.h"
#include "Game/Set/SetAdapter.h"
#include "Game/GameState/GameState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class GrindGadget : public Gadget {
  public:
    /* m_flags bits (name inferred from UpdateBody and ResetFromOwner). */
    enum Flag {
        /* The next UpdateBody sets m_path up again. */
        FLAG_REQUEST_PATH = 0
    };

    GrindGadget(Task *parent, SetAdapter *owner);
    virtual ~GrindGadget();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Selects the stage's PTB file and requests GRINDGADGET.BIN and that file (name inferred). */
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

    /* Enumeration stored in field_0x40 (placeholder names; 4 bytes on GameCube, 1 byte stored with
     * sb at 0x4F0094 in the PS2 release (SLUS-21261)). */
    enum Field0x40 { FIELD_0X40_1 = 1 };

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ Field0x40 field_0x40;
    /* 0x44 */ BitSet32 m_flags; /* Flag bits (hides Task::m_flags) */
    /* 0x48 */ SonicteamUSA::System::PathCtrl m_path;
};
CHECK_SIZEOF(GrindGadget, 0xA0);

/* The PTB files that the initialize hook chooses between: B in Stage::ARKPast1, A in every other
 * stage (names of the pointers inferred). */
static const char *const s_fileA = "A10000GRINDOBJ_GR.PTB";
static const char *const s_fileB = "A20401GRINDOBJ_GR.PTB";
static const char *const *s_file = &s_fileA;

const char *GrindGadget::s_name = "GrindGadget";

GrindGadget::GrindGadget(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), field_0x40(FIELD_0X40_1), m_flags(0) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_GRIND_GADGET, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "GRINDGADGET.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));
    UpdateModelMatrix();
    m_flags.Set(FLAG_REQUEST_PATH);
}

GrindGadget::~GrindGadget() {
    if (m_path.IsValid()) {
        PathManager::Instance()->RemovePath(&m_path);
    }
}

void GrindGadget::Initialize() {
    const Stage::Id stage = g_gameState.currentStage.stage;
    if (stage == Stage::ARKPast1) {
        s_file = &s_fileB;
    } else {
        s_file = &s_fileA;
    }

    RequestResource("GRINDGADGET.BIN", REQUEST_BIN);
    RequestResource(*s_file, REQUEST_FILE);
}

void GrindGadget::Finalize() {}

void GrindGadget::Create(SetAdapter *owner) {
    new GrindGadget(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void GrindGadget::UpdateBody(float dt) {
    if (m_flags.Test(FLAG_REQUEST_PATH)) {
        if (m_path.IsValid()) {
            PathManager::Instance()->RemovePath(&m_path);
        }

        SonicteamUSA::System::PathPointList *resource =
            static_cast<SonicteamUSA::System::PathPointList *>(
                ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, *s_file));
        PathManager::Instance()->LoadTransformedPath(
            resource, &m_charInfo->m_position, m_charInfo->m_rotation, m_charInfo->m_rotateOrder,
            &m_path, g_zeroPlane);
        m_flags.Reset(FLAG_REQUEST_PATH);
    }
    m_model->Update(dt);
}

void GrindGadget::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
    m_flags.Set(FLAG_REQUEST_PATH);
}

void GrindGadget::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void GrindGadget::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    m_model->SetMatrix(&matrix);
}

GadgetTypeInfo g_grindGadgetGadgetTypeInfo = {
    "GRINDGADGET",
    GrindGadget::Initialize,
    GrindGadget::Finalize,
    GrindGadget::Create,
    0,
    0,
    0x138D,
    1,
    0,
    10,
    0,
};
