/* ElecCircuitExit (class name from RTTI): the exit gadget of the electric circuit puzzle.
 * File name inferred from the class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order: game C++ is compiled with deferred inlining, which
 * emits a file's functions last-defined first. */
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Math/ToRwMatrix.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include "layout_check.h"

/* ToMatrix34(RwFrame *) precedes ElecCircuitExit in this unit (USA (GUPE8P) 0x802C8068); the
 * original file boundary at that function is not certain. */

class ElecCircuitExit : public Gadget {
  public:
    ElecCircuitExit(Task *parent, SetAdapter *owner);
    virtual ~ElecCircuitExit();
    virtual void UpdateBody(float dt);
    virtual void UpdateDebug(float);
    /* Re-reads the owner's settings (name inferred). */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): both do nothing. */
    static void Initialize();
    static void Finalize();
    /* Creates the exit gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and com id into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Calls m_charCollision's DrawDebug when m_charCollision is not null (name inferred). */
    void DrawDebug();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* 0x3C */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x44 */ boost::weak_ptr<CharInfo> field_0x44;
    /* 0x4C */ u32 field_0x4C;
};
CHECK_SIZEOF(ElecCircuitExit, 0x50);

const char *ElecCircuitExit::s_name = "ElecCircuitExit";

/* A quarter turn about x, as in ElecCircuitEntrance, where it stands the collision cylinder upright
 * (name inferred from there). Nothing in this file reads it. */
static const Angle3 s_colliRotation(0.5f * g_pi, 0.0f, 0.0f);

ElecCircuitExit::ElecCircuitExit(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ELEC_ACCESS_PANEL, CharInfo::CATEGORY_GADGET,
                                      "ElecCircuitExit");
    CopyFromOwner(m_owner);
}

ElecCircuitExit::~ElecCircuitExit() {}

void ElecCircuitExit::UpdateBody(float dt) {}

void ElecCircuitExit::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
}

void ElecCircuitExit::UpdateDebug(float) {
    DrawDebug();
}

void ElecCircuitExit::DrawDebug() {
    if (m_charCollision) {
        m_charCollision->DrawDebug();
    }
}

void ElecCircuitExit::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
}

void ElecCircuitExit::Initialize() {}

void ElecCircuitExit::Finalize() {}

void ElecCircuitExit::Create(SetAdapter *owner) {
    new ElecCircuitExit(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_elecCircuitExitGadgetTypeInfo = {
    "ELEC_EXIT",
    ElecCircuitExit::Initialize,
    ElecCircuitExit::Finalize,
    ElecCircuitExit::Create,
    0,
    0,
    0x7EA,
    1,
    0,
    10,
    0,
};

/* Returns the frame's local-to-world matrix as a Matrix34 (behaviour from the body; name inferred
 * alongside ToMatrix34(const RwMatrix *); frame and its root must be non-null). */
Matrix34 ToMatrix34(RwFrame *frame) {
    RwMatrix *ltm = RwFrameGetLTM(frame);
    return ToMatrix34(ltm);
}
