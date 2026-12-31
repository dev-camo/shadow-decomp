/* MissionClearCollision (class name from RTTI): a gadget that, once the character info that
 * PlayerManager::GetPlayerByUser returns for 0 comes within the parameter "COLLI_RADIUS point" of
 * it, completes the mission of the type that the parameter "0:DK 1:NM 2:HR" gives and finishes,
 * provided there is such a mission and it is neither completed nor failed. Except for
 * Mission::Type::Normal it creates a GiMissionTarget for the type, placed above the gadget
 * (behaviour inferred). File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Common/MissionClearCollision.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Math/Geometry.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"

const char *MissionClearCollision::s_name = "MissionClearCollision";

/* The debug sphere colours of the types 0 (DK), 1 (NM) and 2 (HR). */
static ColorARGB s_colorDK(0x80, 0xE0, 0x10, 0x00);
static ColorARGB s_colorNM(0x80, 0xFF, 0xFF, 0x10);
static ColorARGB s_colorHR(0x80, 0x35, 0xAD, 0xFF);
static ColorARGB *s_sphereColors[] = {&s_colorDK, &s_colorNM, &s_colorHR};

/* How far above the gadget the mission target is placed. */
static const float s_missionTargetHeight = MetersToUnits(4.0f);

MissionClearCollision::MissionClearCollision(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_MISSION_CLEAR_COLLISION, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);

    if (m_params.type != Mission::Type::Normal) {
        m_missionTarget = GiMissionTarget::Create(static_cast<Mission::Type::Id>(m_params.type),
                                                  GiMissionTarget::ORIENTATION_UPRIGHT);
        m_missionTarget->SetVisible(true);

        Vector3 offset(0.0f, s_missionTargetHeight, 0.0f);

        const Vector3 &position = m_charInfo->m_position + offset;
        m_missionTarget->SetPosition(position);
    }
}

MissionClearCollision::~MissionClearCollision() {}

void MissionClearCollision::Initialize() {}

void MissionClearCollision::Finalize() {}

void MissionClearCollision::Create(SetAdapter *owner) {
    new MissionClearCollision(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "0:DK 1:NM 2:HR", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "COLLI_RADIUS point", 0, 0, 0, 50.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_missionClearCollisionGadgetTypeInfo = {
    "MissionClearCollision",
    MissionClearCollision::Initialize,
    MissionClearCollision::Finalize,
    MissionClearCollision::Create,
    0,
    0,
    0x2595,
    1,
    0,
    10,
    s_paramInfo,
};

void MissionClearCollision::UpdateBody(float dt) {
    boost::shared_ptr<CharInfo> character = PlayerManager::Instance()->GetPlayerByUser(0).lock();

    if (character) {
        Vector3 distance = character->m_position - m_charInfo->m_position;

        if (distance.Length() < m_params.radius) {
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()
                    ->GetMission(static_cast<Mission::Type::Id>(m_params.type))
                    .lock();

            if (mission && !mission->IsFailed() && !mission->IsCompleted()) {
                mission->Complete();
                m_owner->Deactivate();
                Finish();
                /* The original returns here: falling through instead shares the destructor calls
                 * with the other path (0x150 bytes instead of 0x16C). */
                return;
            }
        }
    }
}

void MissionClearCollision::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    DrawDebugRange();
}

void MissionClearCollision::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
}

void MissionClearCollision::DrawDebugRange() {
    DrawDebugSphere(m_charInfo->m_position, m_params.radius, *s_sphereColors[m_params.type]);
}
