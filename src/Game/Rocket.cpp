/* The ROCKET gadget (classes described in Game/Rocket.h). File name inferred from the namespace.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The command handlers of both character infos and the rocket model's collision callback are
 * boost::function objects built with boost::bind(&Class::method, this, _1); their manager,
 * invoker and copy functions come from the boost headers. */
#include "Game/Rocket.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/FrameRotationAxes.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/Parachute.h"
#include "Game/PlayerCommands.h"
#include "Game/SharedConstants.h"
#include "Game/UnkFrameSearch_80169E8C.h"
#include "Game/GadgetCharCollision.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;

namespace Rocket {

const char *RocketTask::s_name = "RocketTask";
const char *RocketBase::s_name = "RocketBase";

/* What OnCollision passes to fn_8015AE44 (placeholder name): the hit callback below stores the
 * first character info it is called with in m_hit and sets m_found. */
struct UnkHitContext_80115C28 {
    UnkHitContext_80115C28() : m_found(false) {}

    /* 0x0 */ boost::weak_ptr<CharInfo> m_hit;
    /* 0x8 */ bool m_found;
};
CHECK_SIZEOF(UnkHitContext_80115C28, 0xC);

/* The callback that fn_8015AE44 calls for each character info in the hits (placeholder name): when
 * there is a context that has not found a character yet and the character info is not null, it
 * stores the character info and sets m_found. */
static void fn_80116FEC(boost::shared_ptr<CharInfo> hit, void *arg) {
    UnkHitContext_80115C28 *context = static_cast<UnkHitContext_80115C28 *>(arg);

    if (context != 0 && !context->m_found && hit.get() != 0) {
        context->m_hit = hit;
        context->m_found = true;
    }
}

Rocket::Rocket(const boost::weak_ptr<CharInfo> &owner) {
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
    fn_8034DB60(field_0x68);
}

void Rocket::Update(float dt) {
    m_flags.Reset(FLAG_TOUCHED);

    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_target.get() != 0) {
        m_target->fn_8016761C(dt);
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

            m_target = fn_80166AF4();
            {
                UnkWeakHolder_800CC6C8 weakTarget;
                weakTarget.ptr = m_target;
                m_model->ForAllParts(fn_80169D00, &weakTarget);
                m_target->PlayRefExternal(-1);
            }

            if (!field_0x68.expired()) {
                fn_8034DB60(field_0x68);
            }
            field_0x68 = fn_80169B4C(m_rider, 11);
            AudioManager::Instance()->Play(0x100A, 0, 0);
        }
        break;

    case STATE_FLYING:
        if (Move()) {
            fn_8034DB60(field_0x68);
            m_state = STATE_ARRIVED;
            m_timer = 5.0f;
            UpdateModelMatrix();
            fn_80292A64(m_rider, &m_hangPosition, &m_hangAngles);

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
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = lbl_805E0720;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        m_model->SetMatrix(&matrix);

        Vector3 hangOffset(0.0f, -8.0f, 1.0f);

        m_hangPosition = matrix * hangOffset;
        m_hangAngles.x = 0.0f;
        m_hangAngles.y = m_charInfo->m_rotation.y;
        m_hangAngles.z = 0.0f;
    }
}

void Rocket::SetTransform(const Vector3 *position, UnkRotation3 *rotation) {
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
    case 11:
        if (!m_flags.Test(FLAG_BOARDED)) {
            m_flags.Set(FLAG_BOARDED);

            if (boost::shared_ptr<CharInfo> base = m_owner.lock()) {
                base->ReceiveCommand(new UseCommand(boost::weak_ptr<CharInfo>(m_charInfo)));
            }
        }
        break;

    case 13:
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
        UnkHitContext_80115C28 context;

        fn_8015AE44(&args, fn_80116FEC, &context);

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

    UnkFrameSearch_80169E8C mount;
    mount.id = 0x7D3;
    m_model->ForAllParts(fn_80169E8C, &mount);
    if (mount.frame != 0) {
        m_mountMatrix = RwFrameGetLTM(mount.frame);
    }

    UnkFrameSearch_80169E8C base;
    base.id = 0x7D0;
    m_model->ForAllParts(fn_80169E8C, &base);
    if (base.frame != 0) {
        m_baseFrame = base.frame;
        m_baseMatrix = m_baseFrame->modelling;
    }

    UpdateModelMatrix();
}

RocketBase::~RocketBase() {}

void RocketBase::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_rocket.get() != 0) {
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
        /* Matching workaround: the two states that wait are listed. With them the switch has the
         * original's shape, a compare with 0 and a branch for values below 0 (USA (GUPE8P)
         * 0x80114F0C-0x80114F18); without them it has one branch fewer and UpdateBody is 57 words
         * instead of 58. Revisit if the original's handling of these states is found. */
        break;
    }
}

void RocketBase::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model.get() != 0) {
        m_model->DrawDebug();

        Vector3 start(0.0f, 0.0f, 0.0f);
        Vector3 end(0.0f, m_params.distance, 0.0f);
        Vector3 mount(m_mountMatrix->pos.x, m_mountMatrix->pos.y, m_mountMatrix->pos.z);
        Matrix34 matrix;

        matrix = lbl_805E0720;
        matrix.Translate(mount);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(DegreesToRadians(-m_params.angle));
        start = matrix * start;
        end = matrix * end;
        DrawDebugLine(Line(start, end), g_defaultDebugColor);

        UnkRotation3 rotation(fn_8000AB90(90.0f), 0.0f, 0.0f);
        DrawDebugCylinder(end, rotation, 0, m_params.distance, Parachute::Parachute::s_driftRadius);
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
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = lbl_805E0720;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }

    if (m_baseFrame != 0) {
        fn_800E9C64(m_baseFrame, rwCOMBINEREPLACE, DegreesToRadians(-m_params.angle));
        RwFrameTransform(m_baseFrame, &m_baseMatrix, rwCOMBINEPOSTCONCAT);
    }

    if (m_mountMatrix != 0 && m_rocket.get() != 0) {
        Vector3 position(m_mountMatrix->pos.x, m_mountMatrix->pos.y, m_mountMatrix->pos.z);
        UnkRotation3 rotation;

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
    case 13:
        if (m_state == STATE_READY) {
            Task *parent = TaskManager::Instance()->GetTaskRoot(11);

            new RocketTask(parent, m_rocket);
            m_rocket.reset();
            m_state = STATE_LAUNCHED;
        }
        break;

    case 14:
        if (m_state == STATE_LAUNCHED) {
            m_state = STATE_EMPTY;
        }
        break;
    }
}

} // namespace Rocket

extern "C" void fn_80114938(void) {
    RequestResource("ROCKET.BIN", REQUEST_BIN);
}

extern "C" void fn_80114934(void) {}

void Rocket::RocketBase::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new RocketBase(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {4, "angle", 0, 0, 0, 0.0f, 0.0f, 360.0f, fn_800CBC20, 0},
    {4, "distance", 0, 0, 0, 10.0f, 0.0f, 10000.0f, fn_800CBC20, 0},
    {0},
};

GadgetTypeInfo lbl_80526D4C = {
    "ROCKET", fn_80114938, fn_80114934, Rocket::RocketBase::Create, 0, 0, 0xE, 1,
    0,        10,          s_paramInfo,
};
