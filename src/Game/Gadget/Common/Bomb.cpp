/* The BOMB gadget (classes described in Bomb.h). File name inferred from the namespace.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The bomb's two character info handlers and the attack callbacks of the bomb and the blast are
 * boost::function objects built with boost::bind(&Class::method, this, _1); their managers,
 * invokers and copy functions come from the boost headers. */
#include "Game/Gadget/Common/Bomb.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/GadgetCommand.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Common/Target.h"
#include "Game/Gadget/SwitchManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Vehicle/VehicleCollision.h"
#include "Game/Gadget/Common/VacuumBomb.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

namespace Bomb {

const char *BombBlast::s_name = "BombBlast";

Bomb::Bomb() : PickupBase(ID_BOMB) {
    SetName("Bomb");
}

Bomb::Bomb(const boost::weak_ptr<CharInfo> &owner) : PickupBase(ID_BOMB), m_owner(owner) {
    SetName("Bomb");
}

Bomb::~Bomb() {
    if (!m_owner.expired()) {
        boost::shared_ptr<CharInfo> owner(m_owner.lock());

        if (owner) {
            owner->ReceiveCommand(new UseCommand(boost::weak_ptr<CharInfo>(m_charInfo)));
        }
    }
}

void Bomb::Initialize(SetAdapter *owner) {
    m_flags.Clear();
    m_sweepFlags.Set(SWEEP_FLAG_BOUNCE);

    m_charInfo = boost::shared_ptr<PickupCharInfo>(new PickupCharInfo(ID_BOMB));
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Bomb::OnCommand, this, _1));
    m_charInfo->CreateTarget(boost::weak_ptr<CharInfo>(m_charInfo), 30.0f,
                             Target::Status::Vacuum | Target::Status::Weapon);
    m_charInfo->SetName("Bomb");
    m_charInfo->SetCategory(CharInfo::CATEGORY_GADGET);
    m_charInfo->m_grabHandler =
        PickupCharInfo::SetGrabPositionHandler(boost::bind(&Bomb::OnSetGrabPosition, this, _1));

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, "BOMB.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&Bomb::OnDamage, this, _1));
    }

    m_state = STATE_START;
    m_comId = 0;
    SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
}

void Bomb::Update(float dt) {
    if (m_flags.Test(FLAG_MOVING)) {
        UpdateMotion(dt);
    }
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        if (!m_behavior) {
            m_behavior = boost::shared_ptr<ContainerBehavior>(
                new ContainerBehavior(&m_charInfo->m_position, m_model));
        } else {
            m_behavior->Reset(&m_charInfo->m_position, &m_charInfo->m_rotation);
        }
        m_state = STATE_WAITING;
        break;

    case STATE_WAITING:
        if (m_behavior) {
            m_charInfo->m_position.y -= 10.0f;
            m_behavior->SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
            m_behavior->Update();
            m_behavior->GetPosition(&m_charInfo->m_position);
            m_charInfo->m_position.y += MetersToUnits(1.0f);
        }
        if (m_comId > 0 && SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = STATE_BURST;
        }
        SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
        break;

    case STATE_PICKED: {
        /* The state is stored before the locked pointer is released (USA (GUPE8P) 0x800EF2E0),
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
        BombBlast::Create(&m_charInfo->m_position);
        if (boost::shared_ptr<CharInfo> breaker = m_breaker.lock()) {
            AddScore(breaker, SCORE_BOMB);
        }
        m_flags.Set(FLAG_DONE);
        break;

    case STATE_VACUUMED:
        if (boost::shared_ptr<CharInfo> breaker = m_breaker.lock()) {
            AddScore(breaker, SCORE_BOMB);
        }
        m_flags.Set(FLAG_DONE);
        break;
    }

    m_charInfo->SetTargetPosition(&m_charInfo->m_position);
}

bool Bomb::TestFlags(const BitSet32 &flags) {
    if (flags.Test(TEST_PICKED) && m_flags.Test(FLAG_PICKED)) {
        return true;
    }
    if (flags.Test(TEST_DONE) && m_flags.Test(FLAG_DONE)) {
        return true;
    }
    return false;
}

void Bomb::Reset(SetAdapter *owner) {
    if (m_charInfo) {
        owner->GetPosition(&m_charInfo->m_position);
        owner->GetRotation(&m_charInfo->m_rotation);
        owner->GetComId(&m_comId);
        m_charInfo->m_position.y += MetersToUnits(1.0f);
    }
    m_state = STATE_START;
    SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
}

void Bomb::Reset(const Vector3 *position, const Angle3 *rotation) {
    if (m_charInfo) {
        m_charInfo->m_position = *position;
        m_charInfo->m_rotation = *rotation;
        m_charInfo->m_position.y += MetersToUnits(1.0f);
    }
    m_state = STATE_START;
    m_comId = 0;
    SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
}

void Bomb::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    PickupBase::SetTransform(position, rotation);

    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(*position);
        matrix.RotateY(rotation->y);
        matrix.RotateX(rotation->x);
        matrix.RotateZ(rotation->z);
        m_model->SetMatrix(&matrix);
    }
}

void Bomb::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_PICKUP:
        if (m_state == STATE_WAITING && !m_flags.Test(FLAG_PICKED)) {
            m_picker = static_cast<PickupCommand &>(command).m_picker;
            m_charInfo->m_target->ClearFlags(Target::Status::Enabled);
            m_model->DisableCollision(0, -1);
            m_behavior.reset();
            m_state = STATE_PICKED;
            m_flags.Set(FLAG_MOVING);
            m_flags.Set(FLAG_PICKED);
        }
        break;

    case CharCommand::TYPE_THROW:
        if (m_state == STATE_HELD) {
            ThrowCommand &thrown = static_cast<ThrowCommand &>(command);

            m_breaker = thrown.m_thrower;
            m_gravityDirection = thrown.m_up;
            m_gravity = MetersToUnits(-32.0f);
            m_charInfo->m_acceleration.Clear();
            m_charInfo->m_position.y += MetersToUnits(1.0f);
            GetRotZXY(&m_charInfo->m_rotation, &m_grabMatrix);

            m_charInfo->m_velocity = m_grabMatrix.TransformDirection(
                Vector3(0.0f, MetersToUnits(10.0f), MetersToUnits(-15.0f)));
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
            m_charInfo->m_position.y += MetersToUnits(1.0f);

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
            CreateVacuumBomb(&command, m_model, 0, &m_position, &m_rotation);
            m_model.reset();
            m_state = STATE_VACUUMED;
        }
        break;
    }

    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

void Bomb::OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args) {
    m_grabMatrix = *args.m_matrix;

    if (m_state == STATE_HELD) {
        UpdateHeldPosition();
    }
}

void Bomb::UpdateHeldPosition() {
    m_charInfo->m_position = GetMatrixTranslation(m_grabMatrix);
    PickupBase::SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);

    Matrix34 matrix;

    matrix = m_grabMatrix;
    matrix.Translate(0.0f, 10.0f, 0.0f);
    m_model->SetMatrix(&matrix);
}

void Bomb::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_WAITING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if (attack->m_kindFlags & ATTACK_KIND_JUMP) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }
            m_breaker = attack->m_owner;
            m_state = STATE_BURST;
            param.m_result = ATTACK_RESULT_DESTROYED;
            return;
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

void Bomb::UpdateMotion(float dt) {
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

BombBlast::BombBlast(Task *parent, const Vector3 *position) : Task(parent) {
    m_name = s_name;
    m_position = *position;

    boost::shared_ptr<CharaColliBase> colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_position, 1.0f, 0x40000, CULLING_GROUP_EXPLOSION, 0, g_noOwner, g_zeroVector);

    m_charCollision = CreateGadgetCharCollision(colli);

    Vector3 direction(0.0f, 1.0f, 0.0f);

    PlayCommonEffect(&m_position, &direction, COMMON_EFFECT_BOMB);
    m_state = STATE_START;
    m_timer = 0.0f;
    m_radius = 0.0f;
}

BombBlast::~BombBlast() {}

void BombBlast::Update(float dt) {
    switch (m_state) {
    case STATE_START:
        m_timer = 0.0f;
        m_state = STATE_WAITING;
        m_radius = 5.0f;
        AudioManager::Instance()->Play(SE_CN08_BOMB, &m_position, 0, SE_OPTION_POSITION);
        break;
    case STATE_WAITING:
        m_timer += dt;
        if (m_timer >= 0.13f) {
            m_state = STATE_GROWING;
            m_timer = 0.0f;
            if (m_charCollision) {
                boost::weak_ptr<CharaColliAttack> weakAttack =
                    CharaColliManagerSingleton::Instance()->CreateAttack(m_charCollision->m_colli);

                if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
                    attack->m_attackEnabled = true;
                    attack->m_strength = ATTACK_LEVEL_3;
                    attack->m_damage = 4.0f;
                    attack->m_kindFlags = ATTACK_KIND_EXPLOSION;
                    attack->m_hitBeforeCallback =
                        AttackCallback(boost::bind(&BombBlast::OnHitBefore, this, _1));
                }
                m_charCollision->m_colli->SetSize(m_radius, 0.0f, 0.0f, -2);
            }
        }
        break;
    case STATE_GROWING:
        m_timer += dt;
        if (m_timer >= 0.87f) {
            m_timer = 0.87f;
            m_state = STATE_FINISHED;
        }
        /* The radius grows from 5 to 50 while the timer runs to 0.87. */
        m_radius = (50.0f - 5.0f) / 0.87f * m_timer + 5.0f;
        if (m_radius >= 50.0f) {
            m_radius = 50.0f;
        }
        if (m_charCollision) {
            m_charCollision->m_colli->SetSize(m_radius, 0.0f, 0.0f, -2);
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

void BombBlast::OnHitBefore(AttackCallbackParam &param) {}

} // namespace Bomb

void Bomb::Bomb::Initialize() {
    RequestResource("BOMB.BIN", REQUEST_BIN);
}

void Bomb::Bomb::Finalize() {}

void Bomb::Bomb::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    boost::shared_ptr<GadgetPickup::PickupBase> unit =
        boost::shared_ptr<GadgetPickup::PickupBase>(new Bomb());

    unit->Initialize(owner);
    unit->Reset(owner);
    new GadgetPickup::SetPickupBaseTask(parent, owner, unit);
}

void Bomb::Bomb::Create(const Vector3 *position, const Angle3 *rotation, float radius,
                        const boost::weak_ptr<CharInfo> &owner) {
    boost::shared_ptr<GadgetPickup::PickupBase> unit =
        boost::shared_ptr<GadgetPickup::PickupBase>(new Bomb(owner));

    unit->Initialize(0);
    unit->Reset(position, rotation);

    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    GadgetPickup::PickupBaseTask *task = new GadgetPickup::PickupBaseTask(parent, unit);
    task->SetRadius(radius);
}

void Bomb::BombBlast::Create(const Vector3 *position) {
    new BombBlast(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), position);
}

GadgetTypeInfo g_bombGadgetTypeInfo = {
    "BOMB", Bomb::Bomb::Initialize, Bomb::Bomb::Finalize, Bomb::Bomb::Create, 0, 0, 0xD, 1, 0, 10,
    0,
};
