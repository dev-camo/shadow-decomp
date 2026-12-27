/* The UD_REEL gadget (class described in Game/UpDownReel.h). File name inferred from the class and
 * the namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The callbacks it hands to the character info's command unit and to m_charCollision are
 * boost::function objects built with boost::bind(&UpDownReel::method, this, _1); their manager,
 * invoker and copy functions come from the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/UpDownReel.h"
#include "Game/AdjustAngle.h"
#include "Game/AngleConversion.h"
#include "Game/MetersToUnits.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/CharaColliManager.h"
#include "Game/ResourceRequest.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The number of the resource that holds the gadget's models; the descriptor's load hook
 * fn_801273F8 adds it to the list of resources to load (name inferred). */
static const int s_resourceId = 0xE5;

namespace UpDownReel {

/* How far an update without a rider turns the handle back towards 0 (name inferred). */
static const float s_returnStep = DegreesToRadians(4.0f);
/* Added to the handle's y angle for the hang angles (name inferred). */
static const float s_halfTurn = DegreesToRadians(180.0f);

const char *UpDownReel::s_name = "UpDownReel";

/* What the probe callback passes to StoreChar (name inferred). The probe callback fills in
 * m_charInfo and m_line, which StoreChar does not read; StoreChar stores the player in m_hit and
 * sets m_found. */
struct HitContext {
    HitContext() : m_found(false) {}

    /* 0x00 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ boost::weak_ptr<Line> m_line;
    /* 0x10 */ boost::weak_ptr<CharInfo> m_hit;
    /* 0x18 */ bool m_found;
};
CHECK_SIZEOF(HitContext, 0x1C);

/* Stores a player that touches the handle in the context; the last one of several stays (name
 * inferred). The context test before the store is in the original's code (without it the function
 * is 18 words long instead of 20), but m_found is set without it. */
static void StoreChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    HitContext *context = static_cast<HitContext *>(arg);

    if (hit.get() != 0 && context != 0) {
        context->m_hit = hit;
    }

    context->m_found = true;
}

UpDownReel::UpDownReel(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_UP_DOWN_REEL, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&UpDownReel::OnCommand, this, _1));

    m_models[0] = new GadgetModelInfo(RESOURCE_COMMON_GADGET, s_resourceId);
    m_models[0]->CreateModel(0, 0);
    m_models[2] = new GadgetModelInfo(RESOURCE_COMMON_GADGET, s_resourceId);
    m_models[2]->CreateModel(2, 0);
    m_models[1] = new GadgetModelInfo(RESOURCE_COMMON_GADGET, s_resourceId);
    m_models[1]->CreateModel(1, 0);
    m_state = STATE_WAITING;

    boost::shared_ptr<CharaColliBase> probe = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo->m_position, 12.0f, 0x40000, CULLING_GROUP_TRIGGER, 0, g_noOwner, g_zeroVector);

    m_charCollision = CreateGadgetCharCollision(probe);
    m_charCollision->m_collisionCallback =
        GadgetColliDetectCallback(boost::bind(&UpDownReel::OnCollision, this, _1));
    m_line = boost::shared_ptr<Line>(new Line);

    ReadOwner(m_owner);
    UpdateModelMatrix();
}

UpDownReel::~UpDownReel() {
    m_sound.Stop();

    for (int i = 0; i < 3; i++) {
        if (m_models[i] != 0) {
            delete m_models[i];
            m_models[i] = 0;
        }
    }
}

void UpDownReel::UpdateBody(float dt) {
    m_rideFlags.Reset(RIDE_TOUCHED);

    switch (m_state) {
    case STATE_WAITING:
        if (m_params.length - m_params.pos > 0.0f) {
            m_ropeLength += 0.18f;
            if (m_ropeLength >= m_params.length) {
                m_ropeLength = m_params.length;
            }
        } else if (m_params.length - m_params.pos < 0.0f) {
            m_ropeLength -= 0.18f;
            if (m_ropeLength <= m_params.length) {
                m_ropeLength = m_params.length;
            }
        }
        break;
    case STATE_SHORTENING:
        m_ropeLength -= 0.18f;
        if (m_ropeLength <= m_params.pos) {
            m_ropeLength = m_params.pos;
            m_state = STATE_ARRIVED;
            m_sound.Stop();
        }
        break;
    case STATE_LENGTHENING:
        m_ropeLength += 0.18f;
        if (m_ropeLength > m_params.pos) {
            m_ropeLength = m_params.pos;
            m_state = STATE_ARRIVED;
            m_sound.Stop();
        }
        break;
    case STATE_ARRIVED:
        /* The ride stops in this state until command id 12 or ReadOwner sets STATE_WAITING;
         * nothing moves the rope here.
         * Matching workaround: the state is listed as an empty case. With it the switch has the
         * original's shape, a compare with 2 first, then with 0, and an unreachable branch to the
         * end after the default branch (USA (GUPE8P) 0x80127FBC-0x80127FD8); without it the switch
         * compares with 1 first and UpdateBody is 204 words instead of 203. Revisit if the
         * original's handling of this state is found. */
        break;
    }

    UpdateModelMatrix();

    if (m_charCollision.get() != 0) {
        m_charCollision->Update(dt);
    }

    for (int i = 0; i < 3; i++) {
        if (m_models[i] != 0) {
            m_models[i]->Update(dt);
        }
    }

    if (m_rideFlags.Test(RIDE_RIDDEN)) {
        if (m_rideFlags.Test(RIDE_RELEASED)) {
            if (!m_rideFlags.Test(RIDE_NO_LAUNCH)) {
                Launch();
            }

            m_rideFlags.Reset(RIDE_RIDDEN);
            m_rideFlags.Reset(RIDE_RELEASED);
            m_rider.reset();

            if (m_charCollision.get() != 0) {
                m_charCollision->DisableCollisionCallbacks(1.0f);
            }
        } else if (boost::shared_ptr<CharInfo> rider = m_rider.lock()) {
            m_hangAngles = m_handleRotation;
            m_hangAngles.y += s_halfTurn + m_charInfo->m_rotation.y;
            rider->ReceiveCommand(new Player::TouchHangCommand(
                boost::weak_ptr<CharInfo>(m_charInfo), &m_hangPosition, &m_hangAngles,
                Player::TouchHangCommand::HANG_CAN_JUMP |
                    Player::TouchHangCommand::HANG_CAN_USE_WEAPON,
                4));
        }
    } else {
        m_handleRotation.y = AdjustAngle(0.0f, m_handleRotation.y, s_returnStep);
    }
}

void UpDownReel::OnCollision(ColliDetectArgs &args) {
    if (!m_rideFlags.Test(RIDE_RIDDEN) && !m_rideFlags.Test(RIDE_TOUCHED)) {
        HitContext context;

        context.m_charInfo = m_charInfo;
        context.m_line = m_line;
        ForEachPlayerCharacterHit(args, StoreChar, &context);

        if (context.m_found) {
            if (boost::shared_ptr<CharInfo> hit = context.m_hit.lock()) {
                hit->ReceiveCommand(new Player::TouchHangCommand(
                    boost::weak_ptr<CharInfo>(m_charInfo), &m_hangPosition, &m_hangAngles,
                    Player::TouchHangCommand::HANG_CAN_JUMP |
                        Player::TouchHangCommand::HANG_CAN_USE_WEAPON,
                    4));
            }

            m_rideFlags.Set(RIDE_TOUCHED);
            m_rideFlags.Reset(RIDE_RELEASED);
            m_rider.reset();
        }
    }
}

void UpDownReel::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_charCollision.get() != 0) {
        m_charCollision->DrawDebug();
    }

    /* Queues three debug lines, 20 long, along the x, y and z axes through the point 10 * "pos"
     * below the character info, and a debug line from (0, -14, 0) to (0, -14, 50) in a space 10 *
     * m_ropeLength below the character info, turned by its yaw and by "angle" about x (behaviour
     * inferred). */
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.Translate(0.0f, MetersToUnits(-m_params.pos), 0.0f);
    matrix.RotateY(m_charInfo->m_rotation.y);

    Vector3 center(0.0f, 0.0f, 0.0f);
    center = matrix * center;

    Vector3 start;
    Vector3 end;

    start = end = center;
    start.x -= 10.0f;
    end.x += 10.0f;
    DrawDebugLine(Line(start, end), g_defaultDebugColor);

    start = end = center;
    start.y -= 10.0f;
    end.y += 10.0f;
    DrawDebugLine(Line(start, end), g_defaultDebugColor);

    start = end = center;
    start.z -= 10.0f;
    end.z += 10.0f;
    DrawDebugLine(Line(start, end), g_defaultDebugColor);

    Matrix34 launchMatrix;

    launchMatrix = g_identityMatrix;
    launchMatrix.Translate(m_charInfo->m_position);
    launchMatrix.Translate(0.0f, MetersToUnits(-m_ropeLength), 0.0f);
    launchMatrix.RotateY(m_charInfo->m_rotation.y);
    launchMatrix.RotateX(DegreesToRadians(m_params.angle));

    Vector3 lineStart(0.0f, -14.0f, 0.0f);
    Vector3 lineEnd(0.0f, -14.0f, 50.0f);

    lineStart = launchMatrix * lineStart;
    lineEnd = launchMatrix * lineEnd;
    DrawDebugLine(Line(lineStart, lineEnd), g_colorGreen);
}

void UpDownReel::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_ropeLength = m_params.length;
    m_state = STATE_WAITING;
    m_rideFlags.Clear();
    m_handleRotation.Clear();
}

void UpDownReel::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;

    if (m_models[0] != 0) {
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_models[0]->SetMatrix(&matrix);
    }

    if (m_models[2] != 0) {
        matrix.Scale(1.0f, m_ropeLength, 1.0f);
        m_models[2]->SetMatrix(&matrix);
    }

    if (m_models[1] != 0) {
        matrix.SetIdentity();
        matrix.Translate(m_charInfo->m_position);
        matrix.Translate(0.0f, MetersToUnits(-m_ropeLength), 0.0f);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateY(m_handleRotation.y);
        m_models[1]->SetMatrix(&matrix);

        if (m_charCollision.get() != 0) {
            Vector3 probePosition(0.0f, -8.0f, 0.0f);
            probePosition = matrix * probePosition;
            m_charCollision->m_probe->SetPosition(probePosition);
        }

        Vector3 right(10.0f, -14.0f, 0.0f);
        Vector3 left(-10.0f, -14.0f, 0.0f);

        /* Not written with operator*: the original loads m_line before each call (USA (GUPE8P)
         * 0x80127940 and 0x80127954), and with the operator the compiler loads it after the
         * call. */
        m_line->start = matrix.TransformPoint(right);
        m_line->end = matrix.TransformPoint(left);
        m_hangPosition = (m_line->start + m_line->end) * 0.5f;
    }
}

void UpDownReel::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case 11:
        if (m_state == STATE_WAITING) {
            if (m_params.length - m_params.pos > 0.0f) {
                m_state = STATE_SHORTENING;
                m_sound = PlayLoop(0x1000, this);
            } else if (m_params.length - m_params.pos < 0.0f) {
                m_state = STATE_LENGTHENING;
                m_sound = PlayLoop(0x1000, this);
            }

            m_rideFlags.Set(RIDE_RIDDEN);
            m_rideFlags.Reset(RIDE_RELEASED);
            m_rideFlags.Reset(RIDE_NO_LAUNCH);
            /* Command id 11 is a RideCommand, as in ElecBar's handler, which checks it with
             * dynamic_cast; this handler reads its rider without a check (inferred). */
            m_rider = static_cast<RideCommand &>(command).m_rider;
        }
        break;
    case 12:
        m_rideFlags.Set(RIDE_RELEASED);
        m_state = STATE_WAITING;
        m_sound.Stop();
        break;
    case 15:
        m_rideFlags.Set(RIDE_NO_LAUNCH);
        break;
    case 1: {
        static const float s_inputTurnStep = DegreesToRadians(2.0f);
        AccelerateInputCommand *accelerate = static_cast<AccelerateInputCommand *>(&command);

        /* The original's code tests the command's address (without the test OnCommand is 102
         * words long instead of 104). */
        if (accelerate != 0) {
            float yaw;
            float pitch;

            GetAngleXY(accelerate->m_vector, &pitch, &yaw);
            yaw -= m_charInfo->m_rotation.y;
            m_handleRotation.y = AdjustAngle(yaw, m_handleRotation.y, s_inputTurnStep);
        }
        break;
    }
    }
}

void UpDownReel::Launch() {
    if (boost::shared_ptr<CharInfo> rider = m_rider.lock()) {
        rider->ReceiveCommand(new ClrVelocityCommand(4));

        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(DegreesToRadians(m_params.angle));

        Vector3 velocity(0.0f, 0.0f, 1.0f);

        velocity = matrix * velocity;
        velocity *= m_params.power;

        rider->ReceiveCommand(new SetVelocityCommand(&velocity, 4));
        rider->ReceiveCommand(new Player::LaunchCommand(0, 4));
    }
}

} // namespace UpDownReel

extern "C" void fn_801273F8(void) {
    RequestResourceByIndex(s_resourceId, REQUEST_BIN);
}

extern "C" void fn_801273F4(void) {}

void UpDownReel::UpDownReel::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new UpDownReel(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "length", 0, 0, 0, 1.0f, 1.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "pos", 0, 0, 0, 1.0f, 1.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "angle", 0, 0, 0, 0.0f, -90.0f, 90.0f, GetParamName, 0},
    {PARAM_SINGLE, "power", 0, 0, 0, 400.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_80527FC0 = {
    "UD_REEL", fn_801273F8, fn_801273F4, UpDownReel::UpDownReel::Create, 0, 0, 8, 1,
    0,         10,          s_paramInfo,
};
