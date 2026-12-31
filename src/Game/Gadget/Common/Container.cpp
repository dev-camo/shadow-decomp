/* The CONTAINER gadget (classes described in Container.h). File name inferred from the
 * namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The container's two character info handlers and its damage callback are boost::function objects
 * built with boost::bind(&ContainerNormal::method, this, _1); their manager, invoker and copy
 * functions come from the boost headers. */
#include <cstring>
#include "Game/Gadget/Common/Container.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Common/CommonGadgetFile.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/Common/ItemBox.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Common/Target.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Gadget/Common/VacuumContainer.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Vehicle/VehicleCollision.h"
#include "Game/Gadget/Common/ThrowContainer.h"
#include "Game/Gadget/Common/ContainerSpawn.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SetItem::ItemBox;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* 45 degrees in radians, set by the file's static initialiser; nothing in this file reads it. */
static float s_angle = DegreesToRadians(45.0f);

namespace Container {

ContainerNormal::ContainerNormal() : PickupBase(ID_CONTAINER) {
    SetName("ContainerNormal");
}

ContainerNormal::~ContainerNormal() {}

void ContainerNormal::Initialize(SetAdapter *owner) {
    m_flags.Clear();
    m_sweepFlags.Set(SWEEP_FLAG_BOUNCE);
    owner->GetParams(&m_params, sizeof(m_params));

    m_charInfo = boost::shared_ptr<PickupCharInfo>(new PickupCharInfo(ID_CONTAINER));
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ContainerNormal::OnCommand, this, _1));
    m_charInfo->CreateTarget(boost::weak_ptr<CharInfo>(m_charInfo), 30.0f, Target::Status::Vacuum);
    m_charInfo->SetName("ContainerNormal");
    m_charInfo->SetCategory(CharInfo::CATEGORY_GADGET);
    m_charInfo->m_grabHandler = PickupCharInfo::SetGrabPositionHandler(
        boost::bind(&ContainerNormal::OnSetGrabPosition, this, _1));

    m_modelIndex = m_params.model;
    LoadModel(m_modelIndex);
    m_state = STATE_START;
    SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
}

void ContainerNormal::Update(float dt) {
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
        SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
        break;

    case STATE_PICKED: {
        /* The state is stored before the locked pointer is released (USA (GUPE8P) 0x800F7AB0),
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

    case STATE_THROWN:
        m_flags.Set(FLAG_DONE);
        break;

    case STATE_FLYING:
        SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
        break;

    case STATE_BROKEN:
        SpawnDebris();
        SpawnContents();
        if (boost::shared_ptr<CharInfo> breaker = m_breaker.lock()) {
            AddScore(breaker, GetScoreId());
        }
        m_flags.Set(FLAG_DONE);
        break;

    case STATE_VACUUMED:
        m_flags.Set(FLAG_DONE);
        break;
    }

    m_charInfo->SetTargetPosition(&m_charInfo->m_position);
}

bool ContainerNormal::TestFlags(const BitSet32 &flags) {
    if (flags.Test(TEST_PICKED) && m_flags.Test(FLAG_PICKED)) {
        return true;
    }
    if (flags.Test(TEST_DONE) && m_flags.Test(FLAG_DONE)) {
        return true;
    }
    return false;
}

void ContainerNormal::Reset(SetAdapter *owner) {
    s32 previousModel = m_params.model;

    if (m_charInfo) {
        owner->GetPosition(&m_charInfo->m_position);
        owner->GetRotation(&m_charInfo->m_rotation);
        m_charInfo->m_position.y += MetersToUnits(1.0f);
    }
    owner->GetParams(&m_params, sizeof(m_params));

    if (previousModel != m_params.model) {
        ReleaseModel();
        m_modelIndex = m_params.model;
        LoadModel(m_modelIndex);
    }

    SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
    m_state = STATE_START;
}

void ContainerNormal::SetTransform(const Vector3 *position, const Angle3 *rotation) {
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
    if (m_behavior) {
        m_behavior->SetTransform(position, rotation);
    }
}

void ContainerNormal::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_PICKUP:
        if (m_state == STATE_WAITING && !m_flags.Test(FLAG_PICKED)) {
            PickupCommand &pickup = static_cast<PickupCommand &>(command);

            m_pickTime = 0.0f;
            m_gravityDirection = pickup.m_up;
            m_gravity = MetersToUnits(-32.0f);
            m_pickDuration = pickup.m_duration;
            m_pickStart = m_charInfo->m_position;
            m_pickTarget = pickup.m_position + pickup.m_up * MetersToUnits(1.0f);
            m_picker = pickup.m_picker;
            m_charInfo->m_target->ClearFlags(Target::Status::Enabled);
            m_model->DisableCollision(0, -1);
            m_behavior.reset();
            m_state = STATE_PICKED;
            m_flags.Set(FLAG_PICKED);
            m_flags.Set(FLAG_MOVING);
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
            m_charInfo->m_velocity = m_grabMatrix.TransformDirection(
                Vector3(0.0f, MetersToUnits(10.0f), MetersToUnits(-15.0f)));
            m_model->DisableAllCollisionSettings();

            Angle3 angles;
            GetRotZXY(&angles, &m_grabMatrix);

            Vector3 acceleration = m_gravityDirection * m_gravity;
            CreateThrowContainer(thrown.m_thrower, m_model, m_params.model,
                                 static_cast<Select>(m_params.select), m_params.value, 0.0f, 1.0f,
                                 &m_charInfo->m_position, &angles, &m_charInfo->m_velocity,
                                 acceleration, MetersToUnits(60.0f), GetScoreId());
            m_model.reset();
            m_state = STATE_THROWN;
        }
        break;

    case CharCommand::TYPE_CAST:
        if (m_state == STATE_HELD) {
            CastCommand &cast = static_cast<CastCommand &>(command);

            m_gravityDirection = cast.m_up;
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
            VacuumCommand &vacuum = static_cast<VacuumCommand &>(command);

            m_model->DisableAllCollisionSettings();
            CreateVacuumContainer(&vacuum, m_model, m_params.model,
                                  static_cast<Select>(m_params.select), m_params.value, &m_position,
                                  &m_rotation, GetScoreId());
            m_model.reset();
            m_state = STATE_VACUUMED;
        }
        break;

    case CharCommand::TYPE_SET_TRANSPARENT: {
        SetTransparentCommand &transparent = static_cast<SetTransparentCommand &>(command);

        if (transparent.m_alpha < 1.0f) {
            if (m_model) {
                m_model->SetOpacity(transparent.m_alpha);
            }
        } else {
            if (m_model) {
                m_model->ResetOpacity();
            }
        }
        break;
    }
    }

    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

void ContainerNormal::OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args) {
    m_grabMatrix = *args.m_matrix;

    if (m_state == STATE_HELD) {
        UpdateHeldPosition();
    }
}

void ContainerNormal::UpdateHeldPosition() {
    m_charInfo->m_position = GetMatrixTranslation(m_grabMatrix);
    PickupBase::SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);

    Matrix34 matrix;

    matrix = m_grabMatrix;
    matrix.Translate(0.0f, 10.0f, 0.0f);
    m_model->SetMatrix(&matrix);
}

void ContainerNormal::SpawnDebris() {
    SpawnContainerDebris(m_model, m_params.model, &m_charInfo->m_position, &m_charInfo->m_rotation);
}

void ContainerNormal::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_WAITING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if (attack->m_kindFlags & ATTACK_KIND_JUMP) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }
            m_breaker = attack->m_owner;
            m_state = STATE_BROKEN;
            param.m_result = ATTACK_RESULT_DESTROYED;
            return;
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

void ContainerNormal::UpdateMotion(float dt) {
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
            m_state = STATE_BROKEN;
        }
    }

    m_previousPosition = m_charInfo->m_position;
    m_charInfo->m_acceleration.Clear();
}

void ContainerNormal::SpawnContents() {
    SpawnContainerContents(static_cast<Select>(m_params.select), m_params.value,
                           &m_charInfo->m_position, &m_charInfo->m_rotation);
}

void ContainerNormal::LoadModel(int index) {
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, CommonGadgetFile::CONTAINER_BIN);
    m_model->CreateModel(index, 1);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback =
            AttackCallback(boost::bind(&ContainerNormal::OnDamage, this, _1));
    }
}

void ContainerNormal::ReleaseModel() {
    m_behavior.reset();

    if (m_model) {
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
    }
}

} // namespace Container

void Container::ContainerNormal::Initialize() {
    RequestResourceByIndex(CommonGadgetFile::CONTAINER_BIN, REQUEST_BIN);
}

void Container::ContainerNormal::Finalize() {}

void Container::ContainerNormal::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    boost::shared_ptr<GadgetPickup::PickupBase> unit =
        boost::shared_ptr<GadgetPickup::PickupBase>(new ContainerNormal());

    unit->Initialize(owner);
    unit->Reset(owner);
    new GadgetPickup::SetPickupBaseTask(parent, owner, unit);
}

static const char *s_selectLabels[6] = {"None", "Item", "Weapon", "Ring", "HealUnit", "EnergyCore"};
static const char *s_energyCoreLabels[3] = {"Hero", "Dark", "N/A"};

/* The label callback of the "select" and "value" parameters (name inferred). For "select" it stores
 * the value and returns its label. For "value" it reads the "select" value stored last: for
 * SELECT_ITEM and SELECT_WEAPON (only when the kind is available) it returns the name when that is
 * not null or empty; for SELECT_RING it returns "Ring Num"; for SELECT_ENERGY_CORE and a value of 0
 * or 1 it returns "Hero" or "Dark". Every other case returns "N/A". */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static const char *s_ringNum = "Ring Num";
    static const char *s_notAvailable = "N/A";
    static s32 s_select = 0;

    if (cursor->m_index == 1) {
        s_select = cursor->m_value;
        return s_selectLabels[s_select];
    } else if (cursor->m_index == 2) {
        if (s_select == Container::SELECT_NONE) {
        } else if (s_select == Container::SELECT_ITEM) {
            ItemBox::Type type = static_cast<ItemBox::Type>(cursor->m_value);
            const char *name = ItemBox::GetItemName(type);

            if (name && strcmp(name, "") != 0) {
                return name;
            }
        } else if (s_select == Container::SELECT_WEAPON) {
            Weapon::Kind::Id kind = static_cast<Weapon::Kind::Id>(cursor->m_value);

            if (Weapon::IsAvailable(kind)) {
                const char *name = Weapon::GetName(kind);

                if (name && strcmp(name, "") != 0) {
                    return name;
                }
            }
        } else if (s_select == Container::SELECT_RING) {
            return s_ringNum;
        } else if (s_select == Container::SELECT_HEAL_UNIT) {
        } else if (s_select == Container::SELECT_ENERGY_CORE) {
            if (cursor->m_value >= 0 && cursor->m_value <= 1) {
                return s_energyCoreLabels[cursor->m_value];
            }
        }
        return s_notAvailable;
    }

    return s_notAvailable;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "select", Container::SELECT_NONE, Container::SELECT_NONE,
     Container::SELECT_SECRET, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "value", 0, 0, 3600, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_containerNormalGadgetTypeInfo = {
    "CONTAINER",
    Container::ContainerNormal::Initialize,
    Container::ContainerNormal::Finalize,
    Container::ContainerNormal::Create,
    0,
    0,
    9,
    1,
    0,
    10,
    s_paramInfo,
};
