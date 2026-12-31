/* ElecCristalWallSwitch (class name from RTTI; "Cristal" is the original spelling): a switch of the
 * electric circuit puzzle that turns the switch of its com id on once the nearest character comes
 * within its range. File name inferred from the class. Method names marked "(name inferred)" are
 * not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Gadget/SwitchManager.h"
#include "Game/Common/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class ElecCristalWallSwitch : public Gadget {
  public:
    ElecCristalWallSwitch(Task *parent, SetAdapter *owner);
    virtual ~ElecCristalWallSwitch();
    virtual void UpdateBody(float dt);
    virtual void UpdateDebug(float);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize and Finalize are empty; Create spawns the
     * switch under the Gadget root. */
    static void Initialize();
    static void Finalize();
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, com id and range into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Queues a debug sphere showing the range (name inferred). */
    void DrawDebugRange();
    /* True when the nearest character info is within the range (name inferred). */
    bool IsCharInfoInRange();

    static const char *s_name;

    /* 0x30 */ float m_range; /* the "range" parameter */
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(ElecCristalWallSwitch, 0x40);

const char *ElecCristalWallSwitch::s_name = "ElecCristalWallSwitch";

ElecCristalWallSwitch::ElecCristalWallSwitch(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ELEC_ACCESS_PANEL, CharInfo::CATEGORY_GADGET,
                                      "ElecCristalWallSwitch");
    CopyFromOwner(m_owner);
}

ElecCristalWallSwitch::~ElecCristalWallSwitch() {}

void ElecCristalWallSwitch::UpdateBody(float dt) {
    if (IsCharInfoInRange()) {
        if (SwitchManager::Instance()->GetState(m_comId) != 1) {
            SwitchManager::Instance()->SetState(m_comId, 1);
        }
    }
}

void ElecCristalWallSwitch::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
}

void ElecCristalWallSwitch::UpdateDebug(float) {
    DrawDebugRange();
}

void ElecCristalWallSwitch::DrawDebugRange() {
    DrawDebugSphere(m_charInfo->m_position, m_range, g_defaultDebugColor);
}

void ElecCristalWallSwitch::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetComId(&m_comId);
    owner->GetParams(&m_range, sizeof(m_range));
}

bool ElecCristalWallSwitch::IsCharInfoInRange() {
    boost::shared_ptr<CharInfo> nearest =
        PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();

    if (nearest) {
        float rangeSquared = m_range * m_range;

        const Vector3 &offset = m_charInfo->m_position - nearest->m_position;
        return offset.LengthSquared() <= rangeSquared;
    }

    return false;
}

void ElecCristalWallSwitch::Initialize() {}

void ElecCristalWallSwitch::Finalize() {}

void ElecCristalWallSwitch::Create(SetAdapter *owner) {
    new ElecCristalWallSwitch(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "range", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_elecCristalWallSwitchGadgetTypeInfo = {
    "ELEC_WALLSWITCH",
    ElecCristalWallSwitch::Initialize,
    ElecCristalWallSwitch::Finalize,
    ElecCristalWallSwitch::Create,
    0,
    0,
    0x7E1,
    1,
    0,
    10,
    s_paramInfo,
};
