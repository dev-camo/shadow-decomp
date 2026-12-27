/* The HEALING_UNIT gadget (classes described in Game/HealingUnit.h). File name inferred from the
 * namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The unit's two character info handlers and the blast's collision callback are boost::function
 * objects built with boost::bind(&Class::method, this, _1); their manager, invoker and copy
 * functions come from the boost headers. */
#include "Game/HealingUnit.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetCommand.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/PlayerCommands.h"
#include "Game/Target.h"
#include "Game/CharaColliManager.h"
#include "Game/fn_801072C4.h"
#include "Game/fn_801BFC28.h"
#include "Game/fn_8033F0F8.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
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

        if (owner.get() != 0) {
            owner->ReceiveCommand(new UseCommand(boost::weak_ptr<CharInfo>(m_charInfo)));
        }
    }
}

void HealingUnit::Initialize(SetAdapter *owner) {
    m_flags.Clear();
    m_sweepFlags.Set(1);

    m_charInfo = boost::shared_ptr<PickupCharInfo>(new PickupCharInfo(ID_HEALING_UNIT));
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&HealingUnit::OnCommand, this, _1));
    m_charInfo->fn_801E4160(boost::weak_ptr<CharInfo>(m_charInfo), 0x80, 30.0f);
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
    if (m_model.get() != 0) {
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

        if (picker.get() != 0) {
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
        fn_80107060(m_picker, &m_charInfo->m_position, 0);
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
    m_charInfo->fn_801E413C(&targetPosition);
}

bool HealingUnit::TestFlags(const UnkBitFlags_80014E04 &flags) {
    if (flags.Test(0) && m_flags.Test(FLAG_PICKED)) {
        return true;
    }
    if (flags.Test(1) && m_flags.Test(FLAG_DONE)) {
        return true;
    }
    return false;
}

void HealingUnit::ResetFromOwner(SetAdapter *owner) {
    if (m_charInfo.get() != 0) {
        owner->GetPosition(&m_charInfo->m_position);
        owner->GetRotation(&m_charInfo->m_rotation);
    }
    m_state = STATE_START;
    SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
}

void HealingUnit::ResetTransform(const Vector3 *position, const UnkRotation3 *rotation) {
    if (m_charInfo.get() != 0) {
        m_charInfo->m_position = *position;
        m_charInfo->m_rotation = *rotation;
    }
    m_state = STATE_START;
    SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
}

void HealingUnit::SetTransform(const Vector3 *position, const UnkRotation3 *rotation) {
    PickupBase::SetTransform(position, rotation);

    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix.SetIdentity();
        matrix.Translate(*position);
        matrix.RotateY(rotation->y);
        m_model->SetMatrix(&matrix);
    }
}

void HealingUnit::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case 0x11: /* PickupCommand */
        if (m_state == STATE_WAITING && !m_flags.Test(FLAG_PICKED)) {
            m_picker = static_cast<PickupCommand &>(command).m_picker;
            m_charInfo->m_target->ClearFlags(1);
            m_model->DisableCollision(0, -1);
            m_state = STATE_PICKED;
            m_flags.Set(FLAG_PICKED);
            m_flags.Set(FLAG_MOVING);
        }
        break;

    case 0x13: /* ThrowCommand */
        if (m_state == STATE_HELD) {
            field_0x90 = static_cast<ThrowCommand &>(command).field_0x1C;
            field_0x8C = MetersToUnits(-32.0f);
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

    case 0x12: /* CastCommand */
        if (m_state == STATE_HELD) {
            field_0x90 = static_cast<CastCommand &>(command).field_0x1C;
            field_0x8C = MetersToUnits(-32.0f);
            m_charInfo->m_acceleration.Clear();

            m_charInfo->m_velocity = m_grabMatrix.TransformDirection(
                Vector3(0.0f, MetersToUnits(10.0f), MetersToUnits(0.0f)));
            m_state = STATE_FLYING;
            m_flags.Set(FLAG_ACCELERATE);
            m_flags.Set(FLAG_MOVING);
            m_flags.Set(FLAG_SWEEP);
        }
        break;

    case 0x14: /* VacuumCommand */
        if (m_state == STATE_WAITING) {
            m_model->DisableAllCollisionSettings();
            fn_8033F0F8(&command, m_model, 1, &m_position, &m_rotation);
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
        m_charInfo->m_acceleration += field_0x90 * field_0x8C;
    }
    IntegrateMotion(&m_charInfo->m_position, &m_charInfo->m_velocity, &m_charInfo->m_acceleration,
                    1.0f, dt);

    if (m_flags.Test(FLAG_SWEEP)) {
        Vector3 movement = m_charInfo->m_position - m_previousPosition;
        Vector3 position = m_previousPosition;

        /* Matching workaround: the manager is fetched on its own and not used. The original calls
         * the getter at this point and discards r3 (USA (GUPE8P) 0x80107FBC, before 0 is loaded as
         * fn_801BFC28's first argument), as all seven callers of fn_801BFC28 that pass 0 there do
         * (see fn_801BFC28.h); the source form behind the call, probably a shared inline wrapper,
         * is unknown. Revisit when one of those callers or the wrapper is recovered. */
        CharaColliManagerSingleton::Instance();
        if (fn_801BFC28(0, &position, &movement, &m_sweepFlags, 0, 10.0f)) {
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

    if (context != 0) {
        hit->ReceiveCommand(new RecoverCommand(context->m_owner, context->m_amount));
    }
}

HealingBlast::HealingBlast(Task *parent, const boost::weak_ptr<CharInfo> &owner,
                           const Vector3 *position, int type, float amount)
    : Task(parent) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_HEALING_UNIT, CharInfo::CATEGORY_GADGET, "HealingBlast");
    m_charInfo->m_position = *position;

    float radius = 0.0f;
    int effectId = 0;
    switch (type) {
    case 0:
        radius = 20.0f;
        effectId = 0xC5;
        break;
    case 1:
        radius = 40.0f;
        effectId = 0x2DA;
        break;
    }

    boost::shared_ptr<CharaColliBase> probe = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo->m_position, radius, 0x40000, 3, 0, g_noOwner, g_zeroVector);

    m_charCollision = CreateGadgetCharCollision(probe);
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

        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
}

void HealingBlast::Update(float dt) {
    switch (m_state) {
    case STATE_START:
        m_state = STATE_RUNNING;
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

    if (m_charCollision.get() != 0) {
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

/* The descriptor's first hook: adds HEALINGUNIT.BIN to the resource requests (RequestResource with
 * REQUEST_BIN). */
extern "C" void fn_801074E0(void) {
    RequestResource("HEALINGUNIT.BIN", REQUEST_BIN);
}

/* The descriptor's second hook: does nothing. */
extern "C" void fn_801074DC(void) {}

void HealingUnit::HealingUnit::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);
    boost::shared_ptr<GadgetPickup::PickupBase> unit =
        boost::shared_ptr<GadgetPickup::PickupBase>(new HealingUnit());

    unit->Initialize(owner);
    unit->ResetFromOwner(owner);
    new GadgetPickup::SetPickupBaseTask(parent, owner, unit);
}

/* Initializes the unit without an owner, moves it to position and rotation, and creates the task
 * that updates it under task root 11 (only when the allocation succeeds), calling its SetRadius
 * with radius without testing the allocation (placeholder name).
 *
 * Matching workaround: unit is a non-const reference, a spelling inferred from the bytes: with a
 * const reference the object-pointer load for the first virtual call moves from function offset
 * 0x28 (USA (GUPE8P) 0x80107384) to 0x1C, ahead of the two argument register copies and the
 * argument 0, so the four words at 0x1C-0x28 differ. Revisit when a caller of another shape or
 * the original helper is recovered. */
static void fn_8010735C(boost::shared_ptr<GadgetPickup::PickupBase> &unit, const Vector3 *position,
                        const UnkRotation3 *rotation, float radius) {
    unit->Initialize(0);
    unit->ResetTransform(position, rotation);

    Task *parent = TaskManager::Instance()->GetTaskRoot(11);
    GadgetPickup::PickupBaseTask *task = new GadgetPickup::PickupBaseTask(parent, unit);
    task->SetRadius(radius);
}

extern "C" void fn_801072C4(const Vector3 *position, const UnkRotation3 *rotation,
                            const boost::weak_ptr<CharInfo> &owner, float radius) {
    boost::shared_ptr<GadgetPickup::PickupBase> unit =
        boost::shared_ptr<GadgetPickup::PickupBase>(new HealingUnit::HealingUnit(owner));

    fn_8010735C(unit, position, rotation, radius);
}

extern "C" void fn_801070CC(const Vector3 *position, const UnkRotation3 *rotation, float radius) {
    boost::shared_ptr<GadgetPickup::PickupBase> unit =
        boost::shared_ptr<GadgetPickup::PickupBase>(new HealingUnit::HealingUnit());

    fn_8010735C(unit, position, rotation, radius);
}

extern "C" void fn_80107060(const boost::weak_ptr<CharInfo> &owner, const Vector3 *position,
                            int type) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new HealingUnit::HealingBlast(parent, owner, position, type, 1.0f);
}

GadgetTypeInfo lbl_80526234 = {
    "HEALING_UNIT",
    fn_801074E0,
    fn_801074DC,
    HealingUnit::HealingUnit::Create,
    0,
    0,
    0x38,
    1,
    0,
    10,
    0,
};
