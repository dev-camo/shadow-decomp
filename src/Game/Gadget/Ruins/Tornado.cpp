/* Tornado (class name from RTTI; the gadget's descriptor is "TORNADO"): a tornado that takes the
 * characters the TornadoCollision tasks hand to its character info (TornadoCharInfo), carries each
 * of them up round its cylinder with a TornadoTowing task and launches them (behaviour inferred).
 * File name inferred from the class. Method and member names are inferred. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Ruins/Tornado.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharInfoTable.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include <algorithm>
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraManager;

const char *TornadoTowing::s_name = "TornadoTowing";

const char *Tornado::s_name = "Tornado";

TornadoCharInfo::TornadoCharInfo(Id id, Tornado *tornado)
    : GadgetCharInfo(id), m_tornado(tornado) {}

/* The original has this destructor, as a global function, right after AttachTarget, with the
 * class's vtable in this file. */
TornadoCharInfo::~TornadoCharInfo() {}

bool TornadoCharInfo::AttachTarget(int comId, boost::shared_ptr<CharInfo> victim) {
    if (comId == m_tornado->m_comId) {
        m_tornado->AddTowing(victim);
        return true;
    }

    return false;
}

TornadoTowing::TornadoTowing(Task *parent, Tornado *tornado, boost::shared_ptr<CharInfo> charInfo)
    : Task(parent), m_tornado(tornado), m_state(STATE_START), m_charInfo(charInfo) {
    m_name = s_name;

    charInfo->ReceiveCommand(new Player::IgnoreInputCommand(
        Player::IgnoreInputCommand::MODE_START, Player::IgnoreInputCommand::KIND_INPUT));
    charInfo->ReceiveCommand(new Player::StreamCommand(true, 4));
    charInfo->ReceiveCommand(new Player::InvincibleCommand(true, 4));

    m_position = charInfo->m_position;
    Vector3 position = m_position;
    Vector3 center = m_tornado->m_charInfo->m_position;
    position.y = 0.0f;
    center.y = 0.0f;
    Vector3 toCenter = center - position;

    float distance = toCenter.Length();

    if (distance > m_tornado->m_params.cylinderRadius) {
        /* Outside the cylinder the start is the point where a tangent from the character touches
         * the cylinder, on the side that the parameter "TURN" selects. */
        float angle = std::asin(m_tornado->m_params.cylinderRadius / distance);
        float cosine = std::cos(angle);
        float tangentLength = cosine * distance;

        Vector3 direction = toCenter.Normalized();

        if (m_tornado->m_params.turn != TornadoParams::TURN_LEFT) {
            direction = RotateY(direction, angle);
        } else {
            direction = RotateY(direction, -angle);
        }

        direction = direction * tangentLength;
        m_start = m_position + direction;
        m_start.y = m_tornado->m_charInfo->m_position.y - m_tornado->m_params.cylinderY;
    } else if (distance != 0.0f) {
        /* Inside it the start is the point of the cylinder's surface at right angles to the
         * direction to the centre, on the side that "TURN" selects. */
        Vector3 sideways = m_tornado->m_params.turn != TornadoParams::TURN_LEFT
                               ? Cross(Vector3(0.0f, 1.0f, 0.0f), toCenter)
                               : Cross(toCenter, Vector3(0.0f, 1.0f, 0.0f));

        sideways.Normalize();
        sideways *= m_tornado->m_params.cylinderRadius;
        m_start = sideways + m_tornado->m_charInfo->m_position;
        m_start.y = m_tornado->m_charInfo->m_position.y - m_tornado->m_params.cylinderY;
    } else {
        /* On the axis the start is the point of the surface in the z direction. */
        Vector3 offset = Vector3(0.0f, 0.0f, 1.0f) * m_tornado->m_params.cylinderRadius;

        m_start = offset + m_tornado->m_charInfo->m_position;
        m_start.y = m_tornado->m_charInfo->m_position.y - m_tornado->m_params.cylinderY;
    }

    m_direction = m_start - m_position;
    m_direction.Normalize();

    CameraManager::Instance()->StartShake(-1.0f, 12.0f, 10.0f, 0);

    if (charInfo->IsPlayerCharacter()) {
        m_vibration = Vibration::StartLoop(7, Vibration::PAD_ALL);
    }

    m_state = STATE_MOVING;
}

TornadoTowing::~TornadoTowing() {
    if (m_state != STATE_LAUNCHED) {
        boost::shared_ptr<CharInfo> charInfo = m_charInfo.lock();

        if (charInfo) {
            charInfo->ReceiveCommand(new Player::IgnoreInputCommand(
                Player::IgnoreInputCommand::MODE_END, Player::IgnoreInputCommand::KIND_INPUT));
            charInfo->ReceiveCommand(new Player::InvincibleCommand(false, 4));
        }
    }

    CameraManager::Instance()->StopShake(0);
    Vibration::Stop(m_vibration);
    m_tornado->RemoveTowing(this);
}

void TornadoTowing::Update(float dt) {
    boost::shared_ptr<CharInfo> charInfo = m_charInfo.lock();

    if (charInfo) {
        switch (m_state) {
        case STATE_MOVING:
            if (MoveToCylinder(charInfo, dt)) {
                m_state = STATE_RISING;
            }
            break;
        case STATE_RISING:
            if (Rise(charInfo, dt)) {
                m_state = STATE_CIRCLING;
            }
            break;
        case STATE_CIRCLING:
            if (Circle(charInfo, dt)) {
                Launch(charInfo);
                m_state = STATE_LAUNCHED;
                Finish();
            }
            break;
        }
    } else {
        Finish();
    }
}

bool TornadoTowing::MoveToCylinder(boost::shared_ptr<CharInfo> charInfo, float dt) {
    bool reached = false;
    Vector3 toStart = m_start - m_position;

    float step = m_tornado->m_params.turnSpeed * dt;

    if (toStart.Length() <= step) {
        step = toStart.Length();
        reached = true;
    }

    m_position += m_direction * step;
    charInfo->ReceiveCommand(new SetPositionCommand(m_position, 4));
    return reached;
}

bool TornadoTowing::Rise(boost::shared_ptr<CharInfo> charInfo, float dt) {
    bool reached = false;
    float angle = dt * (m_tornado->m_params.turnSpeed / m_tornado->m_params.cylinderRadius);
    Vector3 offset = m_position - m_tornado->m_charInfo->m_position;
    offset.y = 0.0f;

    if (m_tornado->m_params.turn == TornadoParams::TURN_LEFT) {
        offset = RotateY(offset, angle);
    } else {
        offset = RotateY(offset, -angle);
    }

    offset += m_tornado->m_charInfo->m_position;
    offset.y = m_position.y + m_tornado->m_params.upSpeed * dt;

    float top = m_tornado->m_params.cylinderY + m_tornado->m_charInfo->m_position.y;

    if (offset.y > top) {
        offset.y = top;
        m_top = m_tornado->m_charInfo->m_position;
        reached = true;
        m_top.y += m_tornado->m_params.cylinderY;
    }

    m_position = offset;
    charInfo->ReceiveCommand(new SetPositionCommand(m_position, 4));
    return reached;
}

bool TornadoTowing::Circle(boost::shared_ptr<CharInfo> charInfo, float dt) {
    float turnStep = m_tornado->m_params.turnSpeed * dt;
    float upStep = m_tornado->m_params.upSpeed * dt;
    Vector3 offset = m_position - m_top;
    offset.y = 0.0f;

    float radius = offset.Length() - upStep;

    if (radius <= turnStep) {
        return true;
    }

    float angle = turnStep / m_tornado->m_params.cylinderRadius;

    offset.Normalize();

    if (m_tornado->m_params.turn == TornadoParams::TURN_LEFT) {
        offset = RotateY(offset, angle);
    } else {
        offset = RotateY(offset, -angle);
    }

    offset *= radius;
    m_position = m_top + offset;
    charInfo->ReceiveCommand(new SetPositionCommand(m_position, 4));
    return false;
}

void TornadoTowing::Launch(boost::shared_ptr<CharInfo> charInfo) {
    charInfo->ReceiveCommand(new Player::IgnoreInputCommand(
        Player::IgnoreInputCommand::MODE_END, Player::IgnoreInputCommand::KIND_INPUT));
    charInfo->ReceiveCommand(new Player::InvincibleCommand(false, 4));
    charInfo->ReceiveCommand(new Player::IgnoreInputCommand(Player::IgnoreInputCommand::KIND_INPUT,
                                                            m_tornado->m_params.noControl));
    charInfo->ReceiveCommand(new ClrVelocityCommand(4));
    charInfo->ReceiveCommand(new SetPositionCommand(m_top, 4));
    charInfo->ReceiveCommand(new SetAngleCommand(
        Angle3(0.0f, m_tornado->m_params.launchY - g_pi, 0.0f), ROTATE_ORDER_ZXY, 4));

    Vector3 velocity(0.0f, 0.0f, 1.0f);
    velocity = RotateX(velocity, m_tornado->m_params.launchX);
    velocity = RotateY(velocity, m_tornado->m_params.launchY);
    velocity *= m_tornado->m_params.launchSpeed;
    charInfo->ReceiveCommand(new SetVelocityCommand(velocity, 4));
    charInfo->ReceiveCommand(new Player::StreamCommand(false, 4));
}

void Tornado::Initialize() {
    RequestResource("TORNADO.BIN", REQUEST_BIN);
}

void Tornado::Finalize() {}

void Tornado::Create(SetAdapter *owner) {
    new Tornado(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

Tornado::Tornado(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;

    m_towings.clear();
    m_towings.reserve(2);

    m_charInfo =
        boost::shared_ptr<TornadoCharInfo>(new TornadoCharInfo(CharInfo::ID_TORNADO, this));
    m_charInfo->SetCategory(CharInfo::CATEGORY_GADGET);
    CharInfoTableSingleton::Instance()->Add(m_charInfo);

    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "TORNADO.BIN");
    m_model->CreateModel(0, 0);
    m_model->SetupMotion("TornadoMtn");
    m_model->EnableMotionLoop("TornadoMtn");
    m_model->EnableMotionYMove();
    m_model->RequestMotion("TornadoMtn");
    UpdateModelMatrix();

    m_sound = PlayLoopAt(SE_Z3046_TORNADO1, &m_charInfo->m_position, this);
}

Tornado::~Tornado() {
    m_sound.Stop();
    CharInfoTableSingleton::Instance()->Remove(m_charInfo);
}

void Tornado::UpdateBody(float dt) {
    UpdateModelMatrix();

    if (m_model) {
        m_model->Update(dt);
    }
}

void Tornado::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
    DrawRange();

    if (m_model) {
        m_model->UpdateMotion();
    }
}

bool Tornado::AddTowing(boost::shared_ptr<CharInfo> charInfo) {
    for (std::vector<TornadoTowing *>::iterator it = m_towings.begin(); it != m_towings.end();
         it++) {
        boost::shared_ptr<CharInfo> towed = (*it)->m_charInfo.lock();

        if (towed == charInfo) {
            return false;
        }
    }

    m_towings.push_back(new TornadoTowing(this, this, charInfo));
    return true;
}

void Tornado::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetComId(&m_comId);
    owner->GetParams(&m_params, sizeof(m_params));

    m_params.turnSpeed = MetersToUnits(m_params.turnSpeed);
    m_params.upSpeed = MetersToUnits(m_params.upSpeed);
    m_params.cylinderRadius = MetersToUnits(m_params.cylinderRadius);
    m_params.cylinderY = 0.5f * MetersToUnits(m_params.cylinderY);
    m_params.cylinderOffsetY = MetersToUnits(m_params.cylinderOffsetY);
    m_params.launchX = DegreesToRadians(m_params.launchX);
    m_params.launchY = DegreesToRadians(m_params.launchY);
    m_params.launchSpeed = MetersToUnits(m_params.launchSpeed);

    m_charInfo->m_position.y += m_params.cylinderOffsetY;
}

void Tornado::UpdateModelMatrix() {
    if (m_model) {
        Vector3 position = m_charInfo->m_position;
        position.y -= m_params.cylinderOffsetY;

        const Vector3 &camera = CameraManager::Instance()->GetEye(0);
        Vector3 toPoint = camera - position;
        Angle3 angles;
        toPoint.y = 0.0f;
        toPoint.Normalize();
        GetAngleXY(toPoint, &angles.x, &angles.y);

        Matrix34 matrix;
        matrix = g_identityMatrix;
        matrix.Translate(position);
        matrix.RotateY(angles.y + g_pi);
        m_model->SetMatrix(&matrix);
    }
}

void Tornado::RemoveTowing(TornadoTowing *towing) {
    std::vector<TornadoTowing *>::iterator it =
        std::find(m_towings.begin(), m_towings.end(), towing);

    if (it != m_towings.end()) {
        m_towings.erase(it);
    }
}

void Tornado::DrawRange() {
    DrawDebugCylinder(m_charInfo->m_position, m_params.cylinderY, m_params.cylinderRadius,
                      Angle3(DegreesToRadians(90.0f), 0.0f, 0.0f), ROTATE_ORDER_XYZ);

    Line line;
    Vector3 direction(0.0f, 0.0f, 1.0f);

    line.start = m_charInfo->m_position;
    line.start.y += m_params.cylinderY;
    direction = RotateX(direction, m_params.launchX);
    direction = RotateY(direction, m_params.launchY);
    direction *= 0.1f * m_params.launchSpeed;
    line.end = line.start + direction;
    DrawDebugLine(line, 5.0f, ColorARGB(255, 255, 0, 0));
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "TURN 0:L 1:R", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "TURN_SPEED m/s", 0, 0, 0, 50.0f, 0.1f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "UP_SPEED m/s", 0, 0, 0, 20.0f, 0.1f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "CYLINDER_R m", 0, 0, 0, 20.0f, 1.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "CYLINDER_Y m", 0, 0, 0, 40.0f, 1.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "CYLINDER_OFFSET_Y m", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "LAUNCH_X deg", 0, 0, 0, -30.0f, -180.0f, 180.0f, GetParamName, 0},
    {PARAM_SINGLE, "LAUNCH_Y deg", 0, 0, 0, 0.0f, -180.0f, 180.0f, GetParamName, 0},
    {PARAM_SINGLE, "LAUNCH_SPEED m/s", 0, 0, 0, 100.0f, 0.1f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "NO_CONTROL sec", 0, 0, 0, 3.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_tornadoGadgetTypeInfo = {
    "TORNADO", Tornado::Initialize, Tornado::Finalize, Tornado::Create, 0, 0, 0x834, 1, 0,
    10,        s_paramInfo,
};
