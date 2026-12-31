/* The ElecBar gadget and its bars (classes and behaviour described in ElecBar.h). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first), so the bars' methods, defined after the descriptor, come first in
 * the file's code.
 *
 * Each bar's collision callback and command handler are boost::function objects built with
 * boost::bind(&ElecBarSub::OnCollision, this, _1) and boost::bind(&ElecBarSub::OnCommand, this,
 * _1); their managers, invokers and copy functions come from the boost headers. */
#include "Game/Gadget/Cyber/ElecBar.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerHistory.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Math/SharedConstants.h"
#include "Game/System/Task.h"
#include "Game/GameState/GameState.h"
#include "Game/System/MaterialState.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliBase;

const char *ElecBar::s_name = "ElecBar";

ElecBar::ElecBar(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    ReadOwner(owner);
    m_barCount = m_params.numberOfBars;
    CreateBars();
}

ElecBar::~ElecBar() {
    DestroyBars();
}

void ElecBar::UpdateBody(float dt) {
    std::set<ElecBarSub *>::iterator it;

    for (it = m_bars.begin(); it != m_bars.end(); it++) {
        (*it)->Update(dt);
    }
}

void ElecBar::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);

    std::set<ElecBarSub *>::iterator it;

    for (it = m_bars.begin(); it != m_bars.end(); it++) {
        (*it)->CopyFromParent();
    }

    if (m_barCount != m_params.numberOfBars) {
        DestroyBars();
        m_barCount = m_params.numberOfBars;
        CreateBars();
    }
}

/* Updates every bar, then draws the box the bars move in (behaviour inferred). */
void ElecBar::UpdateDebug(float dt) {
    std::set<ElecBarSub *>::iterator it;

    for (it = m_bars.begin(); it != m_bars.end(); it++) {
        (*it)->Update(dt);
    }

    Vector3 center = m_position;
    Vector3 halfSize;

    halfSize.x = 0.5f * (10.0f * m_params.scale);
    if (m_params.type == ElecBarParams::TYPE_VERTICAL) {
        center.y += 0.5f * m_params.offset;
        halfSize.y = 0.5f * m_params.offset;
        halfSize.z = 2.0f;
    } else {
        center.z += 0.5f * -m_params.offset;
        halfSize.y = 2.0f;
        halfSize.z = 0.5f * m_params.offset;
    }

    DrawDebugBox(center, halfSize, m_rotation, ROTATE_ORDER_XYZ);
}

void ElecBar::CreateBars() {
    for (int i = 0; i < m_barCount; i++) {
        ElecBarSub *bar = new ElecBarSub(this);

        if (bar) {
            bar->m_phase = i * (1.0f / m_params.numberOfBars);
            m_bars.insert(bar);
        }
    }
}

void ElecBar::DestroyBars() {
    std::set<ElecBarSub *>::iterator it;

    for (it = m_bars.begin(); it != m_bars.end(); it++) {
        delete *it;
    }

    m_bars.clear();
}

void ElecBar::Initialize() {
    RequestResource("BAR.BIN", REQUEST_BIN);
}

void ElecBar::Finalize() {}

void ElecBar::Create(SetAdapter *owner) {
    new ElecBar(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static const char *s_typeLabels[2] = {"type< Vertical   >", "type< Horizontal >"};

/* The label callback of the descriptor's first parameter (name inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    switch (cursor->m_index) {
    case 0:
        return s_typeLabels[cursor->m_value];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "scale", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "offset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "moving second", 0, 0, 0, 5.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "hiding second", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "appearing ratio", 0, 0, 0, 0.1f, 0.0f, 1.0f, GetParamName, 0},
    {PARAM_SINGLE, "synchronize", 0, 0, 0, 0.0f, 0.0f, 1.0f, GetParamName, 0},
    {PARAM_SINT32, "number of bars", 1, 1, 9, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_elecBarGadgetTypeInfo = {
    "ELEC_BAR", ElecBar::Initialize, ElecBar::Finalize, ElecBar::Create, 0, 0, 0x7D3, 1, 0,
    10,         s_paramInfo,
};

/* What SendTouchLine needs (name inferred): the bar's character info and its line. */
struct ElecBarHitContext {
    /* 0x0 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x8 */ boost::weak_ptr<Line> m_line;
};
CHECK_SIZEOF(ElecBarHitContext, 0x10);

/* Sends a player that touches the bar a Player::TouchLineCommand with the bar's character info and
 * line (name inferred), unless the player is under external control or its last movement was more
 * than 12 away from the line. The movement runs between the positions of its history records 0 and
 * 1; when they are less than 0.1 apart, the position of record 0 counts alone. When the line has
 * expired, the command is sent without this test. */
static void SendTouchLine(boost::shared_ptr<CharInfo> hit, void *arg) {
    ElecBarHitContext *context = static_cast<ElecBarHitContext *>(arg);

    if (hit && context && !IsPlayerUnderExternalControl(hit)) {
        Player::PlayerBase *player = dynamic_cast<Player::PlayerBase *>(hit.get());

        if (player) {
            boost::shared_ptr<Line> line = context->m_line.lock();

            if (line) {
                float squaredDistance;

                Vector3 first = player->GetHistoryRecord(0)->position;
                Vector3 second = player->GetHistoryRecord(1)->position;
                /* The copy of the difference is the argument (spelling inferred): the original
                 * calls Vector3::Length with the pointer that the copy constructor returns (USA
                 * (GUPE8P) call at 0x80152240). */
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

ElecBarSub::ElecBarSub(ElecBar *parent) : m_parent(parent) {
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_CATCH_STICK, CharInfo::CATEGORY_GADGET, "ElecBar");
    m_charInfo->m_position = m_parent->m_position;
    m_charInfo->m_rotation = m_parent->m_rotation;

    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ElecBarSub::OnCommand, this, _1));

    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "BAR.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableMaterialSetting("mat1");
    m_model->EnableMaterialSetting("mat2");

    Angle3 rotation(0.0f, 0.5f * g_pi, 0.0f);
    boost::shared_ptr<CharaColliBase> colli = CharaColliManagerSingleton::Instance()->CreateCapsule(
        m_charInfo, 0.5f * (10.0f * m_parent->m_params.scale), 2.0f, 0x40000, CULLING_GROUP_TRIGGER,
        0, g_zeroVector, rotation, ROTATE_ORDER_XYZ);
    m_charCollision = CreateGadgetCharCollision(colli);
    m_charCollision->m_collisionCallback =
        GadgetColliDetectCallback(boost::bind(&ElecBarSub::OnCollision, this, _1));

    m_charInfo->m_rotation.x = m_charInfo->m_rotation.z = 0.0f;
    m_line = boost::shared_ptr<Line>(new Line);

    m_offset = 0.0f;
    m_state = STATE_NONE;
    UpdateModelMatrix();
}

ElecBarSub::~ElecBarSub() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

/* Requires a nonzero period and a quotient that fits in an int after truncation. */
static float TimeInCycle(float time, float period);

void ElecBarSub::Update(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    float period = m_parent->m_period;
    float shift = period * (m_parent->m_params.synchronize + m_phase);
    float time = g_gameState.clock.stageTime + shift;

    m_time = TimeInCycle(time, period);

    if (m_time < m_parent->m_fadeTime) {
        if (m_state == STATE_HIDDEN) {
            AudioManager::Instance()->Play(SE_Z2057_ELECBAR, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        m_state = STATE_APPEARING;

        MaterialState *material1 = m_model->GetMaterialState("mat1");
        MaterialState *material2 = m_model->GetMaterialState("mat2");

        m_offset = m_parent->m_speed * m_time;

        u8 value =
            255.0f * (m_offset / (m_parent->m_params.offset * m_parent->m_params.appearingRatio));

        material1->SetColor(value, value, value, value);
        material2->SetColor(value, value, value, value);
    } else if (m_time < m_parent->m_params.movingSecond) {
        if (m_state != STATE_LIT) {
            m_charCollision->EnableCollisionCallbacks();
            m_charCollision->m_collisionCallback =
                GadgetColliDetectCallback(boost::bind(&ElecBarSub::OnCollision, this, _1));

            MaterialState *material1 = m_model->GetMaterialState("mat1");
            MaterialState *material2 = m_model->GetMaterialState("mat2");

            material1->SetColor(0xFF, 0xFF, 0xFF, 0xFF);
            material2->SetColor(0xFF, 0xFF, 0xFF, 0xFF);
        }
        m_state = STATE_LIT;

        m_offset = m_parent->m_speed * m_time;

        float fadeLength = m_parent->m_params.offset * m_parent->m_params.appearingRatio;
        float remaining = std::fabs(m_parent->m_params.offset - m_offset);

        if (remaining < fadeLength) {
            MaterialState *material1 = m_model->GetMaterialState("mat1");
            MaterialState *material2 = m_model->GetMaterialState("mat2");

            u8 value = 255.0f * (remaining / fadeLength);

            material1->SetColor(value, value, value, value);
            material2->SetColor(value, value, value, value);
        }
    } else {
        if (m_state != STATE_HIDDEN) {
            m_charCollision->DisableCollisionCallbacks();

            boost::shared_ptr<CharInfo> rider = m_rider.lock();

            if (rider) {
                rider->ReceiveCommand(new Player::StartActionCommand(4));
            }

            MaterialState *material1 = m_model->GetMaterialState("mat1");
            MaterialState *material2 = m_model->GetMaterialState("mat2");

            material1->SetColor(0, 0, 0, 0);
            material2->SetColor(0, 0, 0, 0);
        }
        m_state = STATE_HIDDEN;
    }

    UpdateModelMatrix();
    m_charCollision->Update(dt);
}

void ElecBarSub::CopyFromParent() {
    m_charInfo->m_position = m_parent->m_position;
    m_charInfo->m_rotation = m_parent->m_rotation;
}

void ElecBarSub::UpdateModelMatrix() {
    Vector3 right(5.0f, 0.0f, 0.0f);
    Vector3 left(-5.0f, 0.0f, 0.0f);
    Vector3 offset;

    if (m_parent->m_params.type == ElecBarParams::TYPE_VERTICAL) {
        Vector3 up(0.0f, m_offset, 0.0f);

        offset = up;
    } else {
        Vector3 back(0.0f, 0.0f, -m_offset);

        offset = back;
    }

    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.Translate(offset);

    /* Not written with operator*: the original loads m_line before each call (USA (GUPE8P)
     * 0x80150D4C and 0x80150DA4), and with the operator the compiler loads it after the call. */
    m_line->start =
        matrix.TransformPoint(right * m_parent->m_params.scale - Vector3(3.75f, 0.0f, 0.0f));
    m_line->end =
        matrix.TransformPoint(left * m_parent->m_params.scale + Vector3(3.75f, 0.0f, 0.0f));

    matrix.Scale(m_parent->m_params.scale, 0.75f, 0.75f);
    if (m_model) {
        m_model->SetMatrix(&matrix);
    }

    m_charCollision->m_colli->SetRangeCenter(&offset, -2);
}

/* The time since the start of the current cycle.
 * Matching workaround: an inferred function (name included); its only caller has it expanded in
 * every release, and none has a copy. That it is a function, here, shows in its conversion
 * constant, which is at 0x805F4860 in USA (GUPE8P), before 5.0f in UpdateModelMatrix. Written in
 * the caller, the constant moves to 0x805F4888. Revisit if a build with a copy turns up. */
static float TimeInCycle(float time, float period) {
    return time - static_cast<int>(time / period) * period;
}

void ElecBarSub::OnCommand(CharCommand &command) {
    if (command.m_type == CharCommand::TYPE_RIDE) {
        RideCommand *ride = dynamic_cast<RideCommand *>(&command);

        if (ride) {
            m_rider = ride->m_rider;
        }
    } else if (command.m_type == CharCommand::TYPE_LEAVE) {
        m_rider.reset();
    }
}

void ElecBarSub::OnCollision(ColliDetectArgs &args) {
    ElecBarHitContext context;

    context.m_charInfo = m_charInfo;
    context.m_line = m_line;
    ForEachPlayerHit(args, SendTouchLine, &context);
}
