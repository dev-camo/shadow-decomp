/* DebugMissionClearCollision (class name from RTTI): the debug counterpart of
 * MissionClearCollision. Once the character info that PlayerManager::GetPlayerByUser returns for 0
 * comes within 10 units of it, it requests StageAction::Goal when its type is BOSS and otherwise
 * marks the mission of that type as in progress and completes it, if there is one that is not
 * completed yet; then it finishes. Until then it turns about its y axis by a quarter turn per unit
 * of dt and queues its debug shapes (behaviour inferred). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/DebugMissionClearCollision.h"
#include "Game/AngleConversion.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/MissionClearCollision.h"
/* The unit's .data, .sdata and .rodata start with the TNumEdit RTTI data that TNumEdit.h
 * reproduces. */
#include "Game/TNumEdit.h"
#include "Game/StageActionManager.h"
#include "Game/Geometry.h"
#include "Game/MissionManager.h"
#include "Game/PlayerManager.h"
/* Matching workaround: nothing in this file uses the next header. It is here for the sound
 * manager's static object and the record of its destructor in the file's .bss (see
 * LanguageSettings.h): one record stands in front of the statics below, and with the object behind
 * them the section has its original size. Revisit if another header of this file turns out to
 * include it. */
#include "Game/GameState.h"
#include "Game/TaskManager.h"

using Sonicteam::System::Geometry::Line;

const char *DebugMissionClearCollision::s_name = "DebugMissionClearCollision";

/* The trigger radius, the half size of the M and the width of its lines. */
static const float s_radius = MetersToUnits(1.0f);
static const float s_markHalfSize = MetersToUnits(0.5f);
static const float s_lineWidth = MetersToUnits(0.1f);

/* The four lines of an M in the gadget's x-y plane. */
static Line s_markLine0(Vector3(-s_markHalfSize, -s_markHalfSize, 0.0f),
                        Vector3(-s_markHalfSize, s_markHalfSize, 0.0f));
static Line s_markLine1(Vector3(-s_markHalfSize, s_markHalfSize, 0.0f), Vector3(0.0f, 0.0f, 0.0f));
static Line s_markLine2(Vector3(0.0f, 0.0f, 0.0f), Vector3(s_markHalfSize, s_markHalfSize, 0.0f));
static Line s_markLine3(Vector3(s_markHalfSize, s_markHalfSize, 0.0f),
                        Vector3(s_markHalfSize, -s_markHalfSize, 0.0f));

/* The debug colours of the four types, for the lines and for the sphere. */
static ColorARGB s_lineColorDK(0xC0, 0xE0, 0x10, 0x00);
static ColorARGB s_sphereColorDK(0x80, 0xE0, 0x10, 0x00);
static ColorARGB s_lineColorNM(0xC0, 0xFF, 0xFF, 0x10);
static ColorARGB s_sphereColorNM(0x80, 0xFF, 0xFF, 0x10);
static ColorARGB s_lineColorHR(0xC0, 0x35, 0xAD, 0xFF);
static ColorARGB s_sphereColorHR(0x80, 0x35, 0xAD, 0xFF);
static ColorARGB s_lineColorBOSS(0xC0, 0xFF, 0xFF, 0xFF);
static ColorARGB s_sphereColorBOSS(0x80, 0xFF, 0xFF, 0xFF);

static Line *s_markLines[] = {&s_markLine0, &s_markLine1, &s_markLine2, &s_markLine3};
static ColorARGB *s_sphereColors[] = {&s_sphereColorDK, &s_sphereColorNM, &s_sphereColorHR,
                                      &s_sphereColorBOSS};
static ColorARGB *s_lineColors[] = {&s_lineColorDK, &s_lineColorNM, &s_lineColorHR,
                                    &s_lineColorBOSS};

/* Radians per unit of dt. */
static float s_turnSpeed = DegreesToRadians(90.0f);

DebugMissionClearCollision::DebugMissionClearCollision(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_DEBUG_MISSION_CLEAR_COLLISION, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);
}

DebugMissionClearCollision::~DebugMissionClearCollision() {}

void DebugMissionClearCollision::Initialize() {}

void DebugMissionClearCollision::Finalize() {}

void DebugMissionClearCollision::Create(SetAdapter *owner) {
    new DebugMissionClearCollision(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "0:DK 1:NM 2:HR 3:BOSS", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_debugMissionClearCollisionGadgetTypeInfo = {
    "DebugDebugMissionClearCollision",
    DebugMissionClearCollision::Initialize,
    DebugMissionClearCollision::Finalize,
    DebugMissionClearCollision::Create,
    0,
    0,
    0x2592,
    1,
    0,
    10,
    s_paramInfo,
};

void DebugMissionClearCollision::UpdateBody(float dt) {
    boost::shared_ptr<CharInfo> character = PlayerManager::Instance()->GetPlayerByUser(0).lock();

    if (character.get() != 0) {
        Vector3 distance = character->m_position - m_charInfo->m_position;

        if (distance.Length() < s_radius) {
            u32 type = m_params.type;

            if (type == DebugMissionClearCollisionParams::TYPE_BOSS) {
                StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
                m_owner->Deactivate();
                Finish();
                return;
            }

            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(static_cast<Mission::Type::Id>(type)).lock();

            if (mission.get() != 0 && !mission->IsCompleted()) {
                mission->SetInProgress(true);
                mission->Complete();
                m_owner->Deactivate();
                Finish();
                return;
            }
        }
    }

    m_charInfo->m_rotation.y += s_turnSpeed * dt;
    DrawDebugMarker();
}

void DebugMissionClearCollision::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    DrawDebugMarker();
}

void DebugMissionClearCollision::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
}

void DebugMissionClearCollision::DrawDebugMarker() {
    DrawDebugSphere(m_charInfo->m_position, s_radius, *s_sphereColors[m_params.type]);

    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);

    for (u32 i = 0; i < 4; i++) {
        Line line = *s_markLines[i];

        line.start = matrix * line.start;
        line.end = matrix * line.end;
        DrawDebugLine(line, s_lineWidth, *s_lineColors[m_params.type]);
    }
}
