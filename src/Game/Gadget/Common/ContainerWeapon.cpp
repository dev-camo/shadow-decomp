/* The WEAPON_CONTAINER gadget (class described in ContainerWeapon.h). File name inferred from
 * the class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The container's two character info handlers and its damage callback are boost::function objects
 * built with boost::bind(&ContainerWeapon::method, this, _1); their manager, invoker and copy
 * functions come from the boost headers. */
#include <cstring>
#include "Game/Gadget/Common/ContainerWeapon.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Common/CommonGadgetFile.h"
#include "Game/Gadget/GadgetTypeInfo.h"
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

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace Container {

ContainerWeapon::ContainerWeapon() : PickupBase(ID_CONTAINER) {
    SetName("ContainerWeapon");
}

ContainerWeapon::~ContainerWeapon() {}

void ContainerWeapon::Initialize(SetAdapter *owner) {
    m_flags.Clear();
    m_sweepFlags.Set(SWEEP_FLAG_BOUNCE);

    m_charInfo = boost::shared_ptr<PickupCharInfo>(new PickupCharInfo(ID_CONTAINER));
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ContainerWeapon::OnCommand, this, _1));
    m_charInfo->CreateTarget(boost::weak_ptr<CharInfo>(m_charInfo), 30.0f, Target::Status::Vacuum);
    m_charInfo->SetName("ContainerWeapon");
    m_charInfo->SetCategory(CharInfo::CATEGORY_GADGET);
    m_charInfo->m_grabHandler = PickupCharInfo::SetGrabPositionHandler(
        boost::bind(&ContainerWeapon::OnSetGrabPosition, this, _1));

    m_modelIndex = m_params.kind;
    LoadModel(m_modelIndex);
    m_state = STATE_START;
    SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
}

void ContainerWeapon::Update(float dt) {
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
        /* The state is stored before the locked pointer is released (USA (GUPE8P) 0x800FDDC8),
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
        SpawnContainerContents(SELECT_WEAPON, m_params.weapon, &m_charInfo->m_position,
                               &m_charInfo->m_rotation);
        if (boost::shared_ptr<CharInfo> breaker = m_breaker.lock()) {
            AddScore(breaker, SCORE_CONTAINER_WEAPON);
        }
        m_flags.Set(FLAG_DONE);
        break;

    case STATE_VACUUMED:
        m_flags.Set(FLAG_DONE);
        break;
    }

    m_charInfo->SetTargetPosition(&m_charInfo->m_position);
}

bool ContainerWeapon::TestFlags(const BitSet32 &flags) {
    if (flags.Test(TEST_PICKED) && m_flags.Test(FLAG_PICKED)) {
        return true;
    }
    if (flags.Test(TEST_DONE) && m_flags.Test(FLAG_DONE)) {
        return true;
    }
    return false;
}

void ContainerWeapon::Reset(SetAdapter *owner) {
    s32 previousKind = m_params.kind;

    if (m_charInfo) {
        owner->GetPosition(&m_charInfo->m_position);
        owner->GetRotation(&m_charInfo->m_rotation);
        m_charInfo->m_position.y += MetersToUnits(1.0f);
    }
    owner->GetParams(&m_params, sizeof(m_params));

    if (previousKind != m_params.kind) {
        ReleaseModel();
        m_modelIndex = m_params.kind;
        LoadModel(m_modelIndex);
    }

    SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
    m_state = STATE_START;
}

void ContainerWeapon::SetTransform(const Vector3 *position, const Angle3 *rotation) {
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

void ContainerWeapon::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_PICKUP:
        if (m_state == STATE_WAITING && !m_flags.Test(FLAG_PICKED)) {
            PickupCommand &pickup = static_cast<PickupCommand &>(command);

            m_picker = pickup.m_picker;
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
            m_charInfo->m_velocity = m_grabMatrix.TransformDirection(
                Vector3(0.0f, MetersToUnits(10.0f), MetersToUnits(-15.0f)));

            Angle3 angles;
            GetRotZXY(&angles, &m_grabMatrix);

            Vector3 acceleration = m_gravityDirection * m_gravity;
            CreateThrowContainer(thrown.m_thrower, m_model, m_params.kind, SELECT_WEAPON,
                                 m_params.weapon, 0.0f, 1.0f, &m_charInfo->m_position, &angles,
                                 &m_charInfo->m_velocity, acceleration, MetersToUnits(60.0f),
                                 SCORE_CONTAINER_WEAPON);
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
            m_model->DisableAllCollisionSettings();
            CreateVacuumContainer(static_cast<VacuumCommand *>(&command), m_model, m_params.kind,
                                  SELECT_WEAPON, m_params.weapon, &m_position, &m_rotation,
                                  SCORE_CONTAINER_WEAPON);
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

void ContainerWeapon::OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args) {
    m_grabMatrix = *args.m_matrix;

    if (m_state == STATE_HELD) {
        UpdateHeldPosition();
    }
}

void ContainerWeapon::UpdateHeldPosition() {
    m_charInfo->m_position = GetMatrixTranslation(m_grabMatrix);
    PickupBase::SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);

    Matrix34 matrix;

    matrix = m_grabMatrix;
    matrix.Translate(0.0f, 10.0f, 0.0f);
    m_model->SetMatrix(&matrix);
}

void ContainerWeapon::SpawnDebris() {
    SpawnContainerDebris(m_model, m_params.kind, &m_charInfo->m_position, &m_charInfo->m_rotation);
}

void ContainerWeapon::OnDamage(AttackCallbackParam &param) {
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

void ContainerWeapon::UpdateMotion(float dt) {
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

void ContainerWeapon::LoadModel(int index) {
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, CommonGadgetFile::CONTAINERWEAPON_BIN);
    m_model->CreateModel(index, 1);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback =
            AttackCallback(boost::bind(&ContainerWeapon::OnDamage, this, _1));
    }
}

void ContainerWeapon::ReleaseModel() {
    m_behavior.reset();
    m_model->DisableAllCollisionSettings();
    m_model->DeleteAllModels();
}

} // namespace Container

void Container::ContainerWeapon::Initialize() {
    RequestResourceByIndex(CommonGadgetFile::CONTAINERWEAPON_BIN, REQUEST_BIN);
}

void Container::ContainerWeapon::Finalize() {}

void Container::ContainerWeapon::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    boost::shared_ptr<GadgetPickup::PickupBase> unit =
        boost::shared_ptr<GadgetPickup::PickupBase>(new ContainerWeapon());

    unit->Initialize(owner);
    unit->Reset(owner);
    new GadgetPickup::SetPickupBaseTask(parent, owner, unit);
}

/* The label callback of the "weapon" parameter, the table's entry 1 (name inferred): the weapon
 * kind's name when the kind is available and the name is neither null nor empty, otherwise "Not
 * Used". Returns null for any other entry. The original returns "Not Used" in two places, one for a
 * kind without a name (USA (GUPE8P) 0x800FCA60) and one for a rejected kind (0x800FCA68), so each
 * case has its own return. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static const char *s_notUsed = "Not Used";

    if (cursor->m_index == 1) {
        Weapon::Kind::Id kind = static_cast<Weapon::Kind::Id>(cursor->m_value);

        if (Weapon::IsAvailable(kind)) {
            const char *name = Weapon::GetName(kind);

            if (name && strcmp(name, "") != 0) {
                return name;
            }
            return s_notUsed;
        }
        return s_notUsed;
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "kind", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "weapon", Weapon::Kind::HandGun, Weapon::Kind::HandGun, Weapon::Kind::Count - 1,
     0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_containerWeaponGadgetTypeInfo = {
    "WEAPON_CONTAINER",
    Container::ContainerWeapon::Initialize,
    Container::ContainerWeapon::Finalize,
    Container::ContainerWeapon::Create,
    0,
    0,
    0xC,
    1,
    0,
    10,
    s_paramInfo,
};
