/* The HEALING_UNIT gadget (classes described in HealingUnit.h). File name inferred from the
 * namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The unit's two character info handlers and the blast's collision callback are boost::function
 * objects built with boost::bind(&Class::method, this, _1); their manager, invoker and copy
 * functions come from the boost headers. */
#include "Game/Gadget/Common/HealingUnit.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetCommand.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Common/Target.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Vehicle/VehicleCollision.h"
#include "Game/Gadget/Common/VacuumBomb.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;

namespace HealingUnit {

const char *HealingBlast::s_name = "HealingBlast";

/* What SendRecover needs (name inferred): the blast's owner and amount. The original has weak
 * out-of-line copies of its constructor (0x801075DC, which also sets the amount to 0) and
 * destructor (0x80107590), hence the user-declared constructor. */
struct HitContext {
    HitContext() : m_amount(0.0f) {}

    /* 0x0 */ boost::weak_ptr<CharInfo> m_owner;
    /* 0x8 */ float m_amount;
};
CHECK_SIZEOF(HitContext, 0xC);

HealingUnit::HealingUnit() : PickupBase(ID_HEALING_UNIT) {
    SetName("HealingUnit");
}

HealingUnit::HealingUnit(const boost::weak_ptr<CharInfo> &owner)
    : PickupBase(ID_HEALING_UNIT), m_owner(owner) {
    SetName("HealingUnit");
}

HealingUnit::~HealingUnit() {
    if (!m_owner.expired()) {
        boost::shared_ptr<CharInfo> owner(m_owner.lock());

        if (owner) {
            owner->ReceiveCommand(new UseCommand(boost::weak_ptr<CharInfo>(m_charInfo)));
        }
    }
}

void HealingUnit::Initialize(SetAdapter *owner) {
    m_flags.Clear();
    m_sweepFlags.Set(SWEEP_FLAG_BOUNCE);

    m_charInfo = boost::shared_ptr<PickupCharInfo>(new PickupCharInfo(ID_HEALING_UNIT));
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&HealingUnit::OnCommand, this, _1));
    m_charInfo->CreateTarget(boost::weak_ptr<CharInfo>(m_charInfo), 30.0f, Target::Status::Vacuum);
    m_charInfo->SetName("HealingUnit");
    m_charInfo->m_grabHandler = PickupCharInfo::SetGrabPositionHandler(
        boost::bind(&HealingUnit::OnSetGrabPosition, this, _1));

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, "HEALINGUNIT.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));
}

void HealingUnit::Update(float dt) {
    if (m_flags.Test(FLAG_MOVING)) {
        UpdateMotion(dt);
    }
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_WAITING;
        break;

    case STATE_WAITING:
        break;

    case STATE_PICKED: {
        /* The state is stored before the locked pointer is released (USA (GUPE8P) 0x80108654),
         * so the pointer lives until the end of the case. */
        boost::shared_ptr<CharInfo> picker(m_picker.lock());

        if (picker) {
            picker->ReceiveCommand(new ReadyCommand(boost::weak_ptr<CharInfo>(m_charInfo)));
        }
        m_state = STATE_HELD;
        break;
    }

    case STATE_HELD:
        UpdateHeldPosition();
        break;

    case STATE_FLYING:
        SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
        break;

    case STATE_BURST:
        HealingBlast::Create(m_picker, &m_charInfo->m_position, HealingBlast::TYPE_LEVEL1);
        if (boost::shared_ptr<CharInfo> picker = m_picker.lock()) {
            AddScore(picker, SCORE_HEALING_UNIT);
        }
        m_flags.Set(FLAG_DONE);
        break;

    case STATE_VACUUMED:
        m_flags.Set(FLAG_DONE);
        break;
    }

    Vector3 targetPosition = m_charInfo->m_position;
    targetPosition.y += 8.0f;
    m_charInfo->SetTargetPosition(&targetPosition);
}

bool HealingUnit::TestFlags(const BitSet32 &flags) {
    if (flags.Test(TEST_PICKED) && m_flags.Test(FLAG_PICKED)) {
        return true;
    }
    if (flags.Test(TEST_DONE) && m_flags.Test(FLAG_DONE)) {
        return true;
    }
    return false;
}

void HealingUnit::Reset(SetAdapter *owner) {
    if (m_charInfo) {
        owner->GetPosition(&m_charInfo->m_position);
        owner->GetRotation(&m_charInfo->m_rotation);
    }
    m_state = STATE_START;
    SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
}

void HealingUnit::Reset(const Vector3 *position, const Angle3 *rotation) {
    if (m_charInfo) {
        m_charInfo->m_position = *position;
        m_charInfo->m_rotation = *rotation;
    }
    m_state = STATE_START;
    SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
}

void HealingUnit::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    PickupBase::SetTransform(position, rotation);

    if (m_model) {
        Matrix34 matrix;

        matrix.SetIdentity();
        matrix.Translate(*position);
        matrix.RotateY(rotation->y);
        m_model->SetMatrix(&matrix);
    }
}

void HealingUnit::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_PICKUP:
        if (m_state == STATE_WAITING && !m_flags.Test(FLAG_PICKED)) {
            m_picker = static_cast<PickupCommand &>(command).m_picker;
            m_charInfo->m_target->ClearFlags(Target::Status::Enabled);
            m_model->DisableCollision(0, -1);
            m_state = STATE_PICKED;
            m_flags.Set(FLAG_PICKED);
            m_flags.Set(FLAG_MOVING);
        }
        break;

    case CharCommand::TYPE_THROW:
        if (m_state == STATE_HELD) {
            m_gravityDirection = static_cast<ThrowCommand &>(command).m_up;
            m_gravity = MetersToUnits(-32.0f);
            m_charInfo->m_acceleration.Clear();
            GetRotZXY(&m_charInfo->m_rotation, &m_grabMatrix);

            m_charInfo->m_velocity = m_grabMatrix.TransformDirection(
                Vector3(0.0f, MetersToUnits(10.0f), MetersToUnits(-8.0f)));
            m_state = STATE_FLYING;
            m_flags.Set(FLAG_ACCELERATE);
            m_flags.Set(FLAG_MOVING);
            m_flags.Set(FLAG_SWEEP);
        }
        break;

    case CharCommand::TYPE_CAST:
        if (m_state == STATE_HELD) {
            m_gravityDirection = static_cast<CastCommand &>(command).m_up;
            m_gravity = MetersToUnits(-32.0f);
            m_charInfo->m_acceleration.Clear();

            m_charInfo->m_velocity = m_grabMatrix.TransformDirection(
                Vector3(0.0f, MetersToUnits(10.0f), MetersToUnits(0.0f)));
            m_state = STATE_FLYING;
            m_flags.Set(FLAG_ACCELERATE);
            m_flags.Set(FLAG_MOVING);
            m_flags.Set(FLAG_SWEEP);
        }
        break;

    case CharCommand::TYPE_VACUUM:
        if (m_state == STATE_WAITING) {
            m_model->DisableAllCollisionSettings();
            CreateVacuumBomb(&command, m_model, 1, &m_position, &m_rotation);
            m_model.reset();
            m_state = STATE_VACUUMED;
        }
        break;
    }

    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

void HealingUnit::OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args) {
    m_grabMatrix = *args.m_matrix;

    if (m_state == STATE_HELD) {
        UpdateHeldPosition();
    }
}

void HealingUnit::UpdateHeldPosition() {
    m_charInfo->m_position = GetMatrixTranslation(m_grabMatrix);
    m_model->SetMatrix(&m_grabMatrix);
    PickupBase::SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
}

void HealingUnit::UpdateMotion(float dt) {
    if (m_flags.Test(FLAG_ACCELERATE)) {
        m_charInfo->m_acceleration += m_gravityDirection * m_gravity;
    }
    IntegrateMotion(&m_charInfo->m_position, &m_charInfo->m_velocity, &m_charInfo->m_acceleration,
                    1.0f, dt);

    if (m_flags.Test(FLAG_SWEEP)) {
        Vector3 movement = m_charInfo->m_position - m_previousPosition;
        Vector3 position = m_previousPosition;

        /* The original fetches the manager here and does not use it (see VehicleCollision.h). */
        CharaColliManagerSingleton::Instance();
        if (MoveSphereWithCollision(0, &position, &movement, &m_sweepFlags, 10.0f, 0)) {
            m_charInfo->m_position = position;
            m_charInfo->m_velocity = movement * (1.0f / dt);
            m_state = STATE_BURST;
        }
    }

    m_previousPosition = m_charInfo->m_position;
    m_charInfo->m_acceleration.Clear();
}

/* Sends an object in the blast a RecoverCommand with the blast's owner and amount (name
 * inferred). */
static void SendRecover(boost::shared_ptr<CharInfo> hit, void *arg) {
    HitContext *context = static_cast<HitContext *>(arg);

    if (context) {
        hit->ReceiveCommand(new RecoverCommand(context->m_owner, context->m_amount));
    }
}

HealingBlast::HealingBlast(Task *parent, const boost::weak_ptr<CharInfo> &owner,
                           const Vector3 *position, float amount, Type type)
    : Task(parent) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_HEALING_UNIT, CharInfo::CATEGORY_GADGET, "HealingBlast");
    m_charInfo->m_position = *position;

    float radius = 0.0f;
    int effectId = 0;
    switch (type) {
    case TYPE_LEVEL1:
        radius = 20.0f;
        effectId = COMMON_EFFECT_HEALSPHERE;
        break;
    case TYPE_LEVEL2:
        radius = 40.0f;
        effectId = COMMON_EFFECT_HEALSPHERELV2;
        break;
    }

    boost::shared_ptr<CharaColliBase> colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo->m_position, radius, 0x40000, CULLING_GROUP_PLAYER_ATTACK, 0, g_noOwner,
        g_zeroVector);

    m_charCollision = CreateGadgetCharCollision(colli);
    m_charCollision->m_collisionCallback =
        GadgetColliDetectCallback(boost::bind(&HealingBlast::OnCollision, this, _1));

    Vector3 up(0.0f, 1.0f, 0.0f);
    m_effect = PlayCommonEffect(&m_charInfo->m_position, &up, effectId);

    m_amount = amount;
    m_state = STATE_START;
    m_timer = 1.0f;
    m_owner = owner;
}

HealingBlast::~HealingBlast() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        effect->Deactivate();
    }
}

void HealingBlast::Update(float dt) {
    switch (m_state) {
    case STATE_START:
        m_state = STATE_RUNNING;
        break;
    case STATE_UNUSED_1:
        break;
    case STATE_RUNNING:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_state = STATE_FINISHED;
        }
        break;
    case STATE_FINISHED:
        Finish();
        break;
    }

    if (m_charCollision) {
        m_charCollision->Update(dt);
    }
}

void HealingBlast::OnCollision(ColliDetectArgs &args) {
    HitContext context;

    context.m_owner = m_owner;
    context.m_amount = m_amount;
    ForEachRecoverableHit(args, SendRecover, &context);
    m_charCollision->DisableCollisionCallbacks();
}

} // namespace HealingUnit

void HealingUnit::HealingUnit::Initialize() {
    RequestResource("HEALINGUNIT.BIN", REQUEST_BIN);
}

void HealingUnit::HealingUnit::Finalize() {}

void HealingUnit::HealingUnit::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    boost::shared_ptr<GadgetPickup::PickupBase> unit =
        boost::shared_ptr<GadgetPickup::PickupBase>(new HealingUnit());

    unit->Initialize(owner);
    unit->Reset(owner);
    new GadgetPickup::SetPickupBaseTask(parent, owner, unit);
}

/* Initializes the unit without an owner, moves it to position and rotation, and creates the task
 * that updates it under the Gadget root (only when the allocation succeeds), calling its SetRadius
 * with radius without testing the allocation (name inferred).
 *
 * Matching workaround: unit is a non-const reference, a spelling inferred from the bytes: with a
 * const reference the object-pointer load for the first virtual call moves from function offset
 * 0x28 (USA (GUPE8P) 0x80107384) to 0x1C, ahead of the two argument register copies and the
 * argument 0, so the four words at 0x1C-0x28 differ. Revisit when a caller of another shape or the
 * original helper is recovered. */
static void CreatePickupTask(boost::shared_ptr<GadgetPickup::PickupBase> &unit,
                             const Vector3 *position, const Angle3 *rotation, float radius) {
    unit->Initialize(0);
    unit->Reset(position, rotation);

    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    GadgetPickup::PickupBaseTask *task = new GadgetPickup::PickupBaseTask(parent, unit);
    task->SetRadius(radius);
}

void HealingUnit::HealingUnit::Create(const Vector3 *position, const Angle3 *rotation, float radius,
                                      const boost::weak_ptr<CharInfo> &owner) {
    boost::shared_ptr<GadgetPickup::PickupBase> unit =
        boost::shared_ptr<GadgetPickup::PickupBase>(new HealingUnit(owner));

    CreatePickupTask(unit, position, rotation, radius);
}

void HealingUnit::HealingUnit::Create(const Vector3 *position, const Angle3 *rotation,
                                      float radius) {
    boost::shared_ptr<GadgetPickup::PickupBase> unit =
        boost::shared_ptr<GadgetPickup::PickupBase>(new HealingUnit());

    CreatePickupTask(unit, position, rotation, radius);
}

void HealingUnit::HealingBlast::Create(const boost::weak_ptr<CharInfo> &owner,
                                       const Vector3 *position, Type type) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new HealingBlast(parent, owner, position, 1.0f, type);
}

GadgetTypeInfo g_healingUnitGadgetTypeInfo = {
    "HEALING_UNIT",
    HealingUnit::HealingUnit::Initialize,
    HealingUnit::HealingUnit::Finalize,
    HealingUnit::HealingUnit::Create,
    0,
    0,
    0x38,
    1,
    0,
    10,
    0,
};
