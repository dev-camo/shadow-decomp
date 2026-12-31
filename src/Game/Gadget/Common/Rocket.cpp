/* The ROCKET gadget (classes described in Rocket.h). File name inferred from the namespace.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The command handlers of both character infos and the rocket model's collision callback are
 * boost::function objects built with boost::bind(&Class::method, this, _1); their manager,
 * invoker and copy functions come from the boost headers. */
#include "Game/Gadget/Common/Rocket.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/Common/Parachute.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;

namespace Rocket {

const char *RocketTask::s_name = "RocketTask";
const char *RocketBase::s_name = "RocketBase";

/* What StoreChar fills in (name inferred): the first player that touches the rocket, and whether
 * there is one. */
struct HitContext {
    HitContext() : m_found(false) {}

    /* 0x0 */ boost::weak_ptr<CharInfo> m_hit;
    /* 0x8 */ bool m_found;
};
CHECK_SIZEOF(HitContext, 0xC);

/* Stores the first player that touches the rocket in the context (name inferred). */
static void StoreChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    HitContext *context = static_cast<HitContext *>(arg);

    if (context && !context->m_found && hit) {
        context->m_hit = hit;
        context->m_found = true;
    }
}

Rocket::Rocket(boost::weak_ptr<CharInfo> owner) {
    m_owner = owner;
    m_state = STATE_WAITING;
    m_timer = 0.0f;

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ROCKET, CharInfo::CATEGORY_GADGET, "Rocket");
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Rocket::OnCommand, this, _1));

    if (boost::shared_ptr<CharInfo> base = m_owner.lock()) {
        m_charInfo->m_position = base->m_position;
        m_charInfo->m_rotation = base->m_rotation;
    }

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, "ROCKET.BIN");
    m_model->CreateModel("rocket", 0);
    m_model->EnableCollisionSetting("area", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->EnableCollisionSetting("rocket", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback = ColliDetectCallback(boost::bind(&Rocket::OnCollision, this, _1));

    UpdateModelMatrix();
}

Rocket::~Rocket() {
    Vibration::Stop(m_vibration);
}

void Rocket::Update(float dt) {
    m_flags.Reset(FLAG_TOUCHED);

    if (m_model) {
        m_model->Update(dt);
    }
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }

    switch (m_state) {
    case STATE_WAITING:
        break;

    case STATE_IGNITION:
        if (boost::shared_ptr<CharInfo> rider = m_rider.lock()) {
            rider->ReceiveCommand(new Player::TouchHangCommand(
                boost::weak_ptr<CharInfo>(m_charInfo), &m_hangPosition, &m_hangAngles,
                Player::TouchHangCommand::HANG_NO_LET_GO, 4));
        }

        m_timer -= dt;
        if (m_timer < 0.0f) {
            m_model->DisableAllCollisionSettings();
            m_state = STATE_FLYING;

            m_particleCtrl = CreateGadgetParticleCtrl();
            {
                WeakGadgetParticleCtrl weakParticleCtrl;
                weakParticleCtrl.ptr = m_particleCtrl;
                m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
                m_particleCtrl->PlayRefExternal(-1);
            }

            if (!m_vibration.expired()) {
                Vibration::Stop(m_vibration);
            }
            m_vibration = GadgetUtility::StartLoopVibration(m_rider, 11);
            AudioManager::Instance()->Play(SE_CN10_ROCKET, 0, 0);
        }
        break;

    case STATE_FLYING:
        if (Move()) {
            Vibration::Stop(m_vibration);
            m_state = STATE_ARRIVED;
            m_timer = 5.0f;
            UpdateModelMatrix();
            CreateParachute(m_rider, &m_hangPosition, &m_hangAngles);

            if (boost::shared_ptr<CharInfo> base = m_owner.lock()) {
                base->ReceiveCommand(new ReadyCommand(boost::weak_ptr<CharInfo>(m_charInfo)));
            }
        } else if (boost::shared_ptr<CharInfo> rider = m_rider.lock()) {
            rider->ReceiveCommand(new Player::TouchHangCommand(
                boost::weak_ptr<CharInfo>(m_charInfo), &m_hangPosition, &m_hangAngles,
                Player::TouchHangCommand::HANG_NO_LET_GO, 4));
        }
        break;

    case STATE_ARRIVED:
        Move();

        m_timer -= dt;
        if (m_timer < 0.0f) {
            m_state = STATE_FINISHED;
        }
        break;

    case STATE_FINISHED:
        m_flags.Set(FLAG_FINISHED);
        break;
    }

    UpdateModelMatrix();
}

void Rocket::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        m_model->SetMatrix(&matrix);

        Vector3 hangOffset(0.0f, -8.0f, 1.0f);

        m_hangPosition = matrix.TransformPoint(hangOffset);
        m_hangAngles.x = 0.0f;
        m_hangAngles.y = m_charInfo->m_rotation.y;
        m_hangAngles.z = 0.0f;
    }
}

void Rocket::SetTransform(const Vector3 *position, Angle3 *rotation) {
    m_charInfo->m_position = *position;
    m_charInfo->m_rotation = *rotation;
    m_start = m_charInfo->m_position;
    UpdateModelMatrix();
}

void Rocket::SetVelocity(const Vector3 *velocity) {
    m_velocity = *velocity;
}

void Rocket::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_RIDE:
        if (!m_flags.Test(FLAG_BOARDED)) {
            m_flags.Set(FLAG_BOARDED);

            if (boost::shared_ptr<CharInfo> base = m_owner.lock()) {
                base->ReceiveCommand(new UseCommand(boost::weak_ptr<CharInfo>(m_charInfo)));
            }
        }
        break;

    case CharCommand::TYPE_USE:
        if (m_flags.Test(FLAG_BOARDED) && m_state == STATE_WAITING) {
            m_state = STATE_IGNITION;
            m_timer = 0.5f;
        }
        break;
    }
}

bool Rocket::Move() {
    m_charInfo->m_position += m_velocity;

    Vector3 offset = m_charInfo->m_position - m_start;
    if (offset.LengthSquared() > m_distanceSq) {
        return true;
    }
    return false;
}

void Rocket::OnCollision(ColliDetectArgs &args) {
    if (m_state == STATE_WAITING && !m_flags.Test(FLAG_TOUCHED)) {
        HitContext context;

        ForEachPlayerCharacterHit(args, StoreChar, &context);

        if (context.m_found) {
            if (boost::shared_ptr<CharInfo> hit = context.m_hit.lock()) {
                hit->ReceiveCommand(new Player::TouchHangCommand(
                    boost::weak_ptr<CharInfo>(m_charInfo), &m_hangPosition, &m_hangAngles,
                    Player::TouchHangCommand::HANG_NO_LET_GO, 4));
                m_rider = context.m_hit;
                m_flags.Set(FLAG_TOUCHED);
            }
        }
    }
}

RocketTask::RocketTask(Task *parent, boost::shared_ptr<Rocket> rocket) : Task(parent) {
    m_name = s_name;
    m_rocket = rocket;
}

RocketTask::~RocketTask() {}

void RocketTask::Update(float dt) {
    m_rocket->Update(dt);
    if (m_rocket->IsFinished()) {
        Finish();
    }
}

RocketBase::RocketBase(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ROCKET, CharInfo::CATEGORY_GADGET, "RocketBase");
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&RocketBase::OnCommand, this, _1));

    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, "ROCKET.BIN");
    m_model->CreateModel("base", 0);
    m_model->EnableCollisionSetting("base", boost::weak_ptr<CharInfo>(m_charInfo));

    GadgetUtility::FrameSearch mount;
    mount.id = 0x7D3;
    m_model->ForAllParts(GadgetUtility::FindFrame, &mount);
    if (mount.frame) {
        m_mountMatrix = RwFrameGetLTM(mount.frame);
    }

    GadgetUtility::FrameSearch base;
    base.id = 0x7D0;
    m_model->ForAllParts(GadgetUtility::FindFrame, &base);
    if (base.frame) {
        m_baseFrame = base.frame;
        m_baseMatrix = m_baseFrame->modelling;
    }

    UpdateModelMatrix();
}

RocketBase::~RocketBase() {}

void RocketBase::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
    if (m_rocket) {
        m_rocket->Update(dt);
    }

    UpdateModelMatrix();

    switch (m_state) {
    case STATE_EMPTY:
        m_rocket = boost::shared_ptr<Rocket>(new Rocket(boost::weak_ptr<CharInfo>(m_charInfo)));
        m_state = STATE_READY;
        break;

    case STATE_READY:
    case STATE_LAUNCHED:
        /* Nothing to do until a rocket has to be made again. */
        break;
    }
}

void RocketBase::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->DrawDebug();

        Vector3 start(0.0f, 0.0f, 0.0f);
        Vector3 end(0.0f, m_params.distance, 0.0f);
        Vector3 mount(m_mountMatrix->pos.x, m_mountMatrix->pos.y, m_mountMatrix->pos.z);
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(mount);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(DegreesToRadians(-m_params.angle));
        start = matrix.TransformPoint(start);
        end = matrix.TransformPoint(end);
        DrawDebugLine(Line(start, end), g_defaultDebugColor);

        Angle3 rotation(ToRadians(90.0f), 0.0f, 0.0f);
        DrawDebugCylinder(end, m_params.distance, Parachute::Parachute::s_driftRadius, rotation,
                          ROTATE_ORDER_XYZ);
    }
}

void RocketBase::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_EMPTY;
    field_0x9C = 0.0f;
}

void RocketBase::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }

    if (m_baseFrame) {
        RotateX(m_baseFrame, rwCOMBINEREPLACE, DegreesToRadians(-m_params.angle));
        RwFrameTransform(m_baseFrame, &m_baseMatrix, rwCOMBINEPOSTCONCAT);
    }

    if (m_mountMatrix && m_rocket) {
        Vector3 position(m_mountMatrix->pos.x, m_mountMatrix->pos.y, m_mountMatrix->pos.z);
        Angle3 rotation;

        rotation.x = DegreesToRadians(-m_params.angle);
        rotation.y = m_charInfo->m_rotation.y;
        rotation.z = 0.0f;

        Vector3 up(0.0f, 1.0f, 0.0f);
        Matrix34 matrix;

        matrix.SetIdentity();
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(DegreesToRadians(-m_params.angle));

        Vector3 velocity = matrix * up;
        velocity *= 14.0f;

        m_rocket->SetTransform(&position, &rotation);
        m_rocket->SetVelocity(&velocity);
        m_rocket->SetDistance(m_params.distance);
    }
}

void RocketBase::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_USE:
        if (m_state == STATE_READY) {
            Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

            new RocketTask(parent, m_rocket);
            m_rocket.reset();
            m_state = STATE_LAUNCHED;
        }
        break;

    case CharCommand::TYPE_READY:
        if (m_state == STATE_LAUNCHED) {
            m_state = STATE_EMPTY;
        }
        break;
    }
}

} // namespace Rocket

void Rocket::RocketBase::Initialize() {
    RequestResource("ROCKET.BIN", REQUEST_BIN);
}

void Rocket::RocketBase::Finalize() {}

void Rocket::RocketBase::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new RocketBase(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "angle", 0, 0, 0, 0.0f, 0.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "distance", 0, 0, 0, 10.0f, 0.0f, 10000.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_rocketBaseGadgetTypeInfo = {
    "ROCKET",
    Rocket::RocketBase::Initialize,
    Rocket::RocketBase::Finalize,
    Rocket::RocketBase::Create,
    0,
    0,
    0xE,
    1,
    0,
    10,
    s_paramInfo,
};
