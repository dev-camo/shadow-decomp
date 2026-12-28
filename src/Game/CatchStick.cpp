/* The CATCHSTICK gadget (class described in Game/CatchStick.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to the character info's command unit and to m_charCollision are
 * boost::function objects built with boost::bind(&CatchStick::method, this, _1); their managers,
 * invokers and copy functions come from the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CatchStick.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommand.h"
#include "Game/PlayerHistory.h"
#include "Game/TaskManager.h"
#include "Game/CharaColliManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* What SendTouchLine needs (name inferred): the gadget's character info and its line. */
struct CatchStickHitContext {
    /* 0x0 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x8 */ boost::weak_ptr<Line> m_line;
};
CHECK_SIZEOF(CatchStickHitContext, 0x10);

/* Sends a player that touches the stick a Player::TouchLineCommand with the gadget's character info
 * and line (name inferred), unless the player's last movement was more than 12 away from the line.
 * The movement runs between the positions of its history records 0 and 1; when they are less than
 * 0.1 apart, the position of record 0 counts alone. When the line has expired, the command is sent
 * without this test. */
static void SendTouchLine(boost::shared_ptr<CharInfo> hit, void *arg) {
    CatchStickHitContext *context = static_cast<CatchStickHitContext *>(arg);

    if (hit.get() != 0 && context != 0) {
        Player::PlayerBase *player = dynamic_cast<Player::PlayerBase *>(hit.get());

        if (player != 0) {
            boost::shared_ptr<Line> line = context->m_line.lock();

            if (line.get() != 0) {
                float squaredDistance;

                Vector3 first = player->GetHistoryRecord(0)->position;
                Vector3 second = player->GetHistoryRecord(1)->position;
                /* The copy of the difference is the argument (spelling inferred): the original
                 * calls Vector3::Length with the pointer that the copy constructor returns (USA
                 * (GUPE8P) call at 0x800F6078). */
                if (Vector3(first - second).Length() < 0.1f) {
                    squaredDistance = DistanceSquaredToSegment(&first, line.get(), 0);
                } else {
                    Line segment(first, second);

                    squaredDistance = DistanceSquaredBetweenSegments(&segment, line.get(), 0, 0);
                }

                if (squaredDistance > 144.0f) {
                    return;
                }
            }

            hit->ReceiveCommand(new Player::TouchLineCommand(
                boost::weak_ptr<CharInfo>(context->m_charInfo), context->m_line, 4));
        }
    }
}

/* Matching workaround: s_name is defined after SendTouchLine. The original's .sdata has the RTTI
 * records of CharInfo, Player::PlayerObject and Player::PlayerBase, which SendTouchLine's
 * dynamic_cast creates, before s_name, and its .rodata has their names before "CatchStick"; defined
 * before SendTouchLine, s_name and its string come first. Revisit when the original order of
 * definitions in this file is known. */
const char *CatchStick::s_name = "CatchStick";

CatchStick::CatchStick(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CATCH_STICK, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&CatchStick::OnCommand, this, _1));
    ReadOwner(m_owner);

    boost::shared_ptr<CharaColliBase> probe = CharaColliManagerSingleton::Instance()->CreateCapsule(
        m_charInfo, 0x40000, CULLING_GROUP_TRIGGER, 0, g_zeroVector, g_zeroRotation,
        ROTATE_ORDER_XYZ, 0.5f * m_length, 2.0f);

    m_charCollision = CreateGadgetCharCollision(probe);
    m_charCollision->m_collisionCallback =
        GadgetColliDetectCallback(boost::bind(&CatchStick::OnCollision, this, _1));
    m_line = boost::shared_ptr<Line>(new Line);
    UpdateLine();
}

CatchStick::~CatchStick() {}

void CatchStick::UpdateBody(float dt) {
    m_charCollision->Update(dt);
}

void CatchStick::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateLine();
    if (m_charCollision.get() != 0) {
        m_charCollision->m_probe->SetSize(2.0f, -2, 0.0f, 0.5f * m_length);
        m_charCollision->DrawDebug();
        DrawDebugLine(*m_line, g_defaultDebugColor);
    }
}

void CatchStick::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_length, 4);
}

void CatchStick::UpdateLine() {
    Vector3 front(0.0f, 0.0f, 1.0f);
    Vector3 back(0.0f, 0.0f, -1.0f);
    Matrix34 matrix(g_identityMatrix);

    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    matrix.Scale(0.0f, 0.0f, 0.5f * m_length);
    /* Not written with operator*: the original loads m_line before each call (USA (GUPE8P)
     * 0x800F4D84 and 0x800F4DA4), and with the operator the compiler loads it after the call. */
    m_line->start = matrix.TransformPoint(front);
    m_line->end = matrix.TransformPoint(back);
}

void CatchStick::OnCommand(CharCommand &command) {}

void CatchStick::OnCollision(GadgetColliDetectArgs &args) {
    CatchStickHitContext context;

    context.m_charInfo = m_charInfo;
    context.m_line = m_line;
    ForEachPlayerCharacterHit(args, SendTouchLine, &context);
}

void CatchStick::Initialize() {}

void CatchStick::Finalize() {}

void CatchStick::Create(SetAdapter *owner) {
    new CatchStick(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "length", 0, 0, 0, 10.0f, 1.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_catchStickGadgetTypeInfo = {
    "CATCHSTICK",
    CatchStick::Initialize,
    CatchStick::Finalize,
    CatchStick::Create,
    0,
    0,
    0x5A,
    1,
    0,
    10,
    s_paramInfo,
};
