/* The WEAPON_CONTAINER gadget (class described in Game/ContainerWeapon.h). File name inferred from
 * the class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The container's two character info handlers and its attack callback are boost::function objects
 * built with boost::bind(&ContainerWeapon::method, this, _1); their manager, invoker and copy
 * functions come from the boost headers. */
#include <cstring>
#include "Game/ContainerWeapon.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/GadgetParamCursor.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/PlayerCommands.h"
#include "Game/Target.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/VacuumContainer.h"
#include "Game/WeaponItem.h"
#include "Game/fn_801BFC28.h"
#include "Game/ThrowContainer.h"
#include "Game/fn_8033E644.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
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
    m_sweepFlags.Set(1);

    m_charInfo = boost::shared_ptr<PickupCharInfo>(new PickupCharInfo(ID_CONTAINER));
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ContainerWeapon::OnCommand, this, _1));
    m_charInfo->fn_801E4160(boost::weak_ptr<CharInfo>(m_charInfo), 0x80, 30.0f);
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
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        if (m_behavior.get() == 0) {
            m_behavior = boost::shared_ptr<ContainerBehavior>(
                new ContainerBehavior(&m_charInfo->m_position, m_model));
        } else {
            m_behavior->Reset(&m_charInfo->m_position, &m_charInfo->m_rotation);
        }
        m_state = STATE_WAITING;
        break;

    case STATE_WAITING:
        if (m_behavior.get() != 0) {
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

        if (picker.get() != 0) {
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
        fn_8033E828(SELECT_WEAPON, m_params.weapon, &m_charInfo->m_position,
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

    m_charInfo->fn_801E413C(&m_charInfo->m_position);
}

bool ContainerWeapon::TestFlags(const UnkBitFlags_80014E04 &flags) {
    if (flags.Test(0) && m_flags.Test(FLAG_PICKED)) {
        return true;
    }
    if (flags.Test(1) && m_flags.Test(FLAG_DONE)) {
        return true;
    }
    return false;
}

void ContainerWeapon::ResetFromOwner(SetAdapter *owner) {
    s32 previousKind = m_params.kind;

    if (m_charInfo.get() != 0) {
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

void ContainerWeapon::SetTransform(const Vector3 *position, const UnkRotation3 *rotation) {
    PickupBase::SetTransform(position, rotation);

    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(*position);
        matrix.RotateY(rotation->y);
        matrix.RotateX(rotation->x);
        matrix.RotateZ(rotation->z);
        m_model->SetMatrix(&matrix);
    }
    if (m_behavior.get() != 0) {
        m_behavior->SetTransform(position, rotation);
    }
}

void ContainerWeapon::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case 0x11: /* PickupCommand */
        if (m_state == STATE_WAITING && !m_flags.Test(FLAG_PICKED)) {
            PickupCommand &pickup = static_cast<PickupCommand &>(command);

            m_picker = pickup.m_picker;
            m_charInfo->m_target->ClearFlags(1);
            m_model->DisableCollision(0, -1);
            m_behavior.reset();
            m_state = STATE_PICKED;
            m_flags.Set(FLAG_MOVING);
            m_flags.Set(FLAG_PICKED);
        }
        break;

    case 0x13: /* ThrowCommand */
        if (m_state == STATE_HELD) {
            ThrowCommand &thrown = static_cast<ThrowCommand &>(command);

            m_breaker = thrown.field_0x14;
            field_0xB4 = thrown.field_0x1C;
            field_0xB0 = MetersToUnits(-32.0f);
            m_charInfo->m_acceleration.Clear();
            m_charInfo->m_position.y += MetersToUnits(1.0f);
            m_charInfo->m_velocity = m_grabMatrix.TransformDirection(
                Vector3(0.0f, MetersToUnits(10.0f), MetersToUnits(-15.0f)));

            UnkRotation3 angles;
            GetRotZXY(&angles, &m_grabMatrix);

            Vector3 acceleration = field_0xB4 * field_0xB0;
            fn_8027B338(thrown.field_0x14, m_model, m_params.kind, SELECT_WEAPON, m_params.weapon,
                        &m_charInfo->m_position, &angles, &m_charInfo->m_velocity, acceleration,
                        SCORE_CONTAINER_WEAPON, 0.0f, 1.0f, MetersToUnits(60.0f));
            m_model.reset();
            m_state = STATE_THROWN;
        }
        break;

    case 0x12: /* CastCommand */
        if (m_state == STATE_HELD) {
            CastCommand &cast = static_cast<CastCommand &>(command);

            field_0xB4 = cast.field_0x1C;
            field_0xB0 = MetersToUnits(-32.0f);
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

    case 0x14: /* VacuumCommand */
        if (m_state == STATE_WAITING) {
            m_model->DisableAllCollisionSettings();
            fn_80254384(static_cast<VacuumCommand *>(&command), m_model, m_params.kind,
                        SELECT_WEAPON, m_params.weapon, &m_position, &m_rotation,
                        SCORE_CONTAINER_WEAPON);
            m_model.reset();
            m_state = STATE_VACUUMED;
        }
        break;

    case 0x17: { /* SetTransparentCommand */
        SetTransparentCommand &transparent = static_cast<SetTransparentCommand &>(command);

        if (transparent.m_alpha < 1.0f) {
            if (m_model.get() != 0) {
                m_model->SetOpacity(transparent.m_alpha);
            }
        } else {
            if (m_model.get() != 0) {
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
    fn_8033E644(m_model, m_params.kind, &m_charInfo->m_position, &m_charInfo->m_rotation);
}

void ContainerWeapon::OnAttack(AttackCallbackParam &param) {
    if (m_state == STATE_WAITING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock()) {
            if (attack->field_0x40 & 2) {
                param.field_0x54 = 5;
                return;
            }
            m_breaker = attack->m_owner;
            m_state = STATE_BROKEN;
            param.field_0x54 = 3;
            return;
        }
    }

    param.field_0x54 = 5;
}

void ContainerWeapon::UpdateMotion(float dt) {
    if (m_flags.Test(FLAG_ACCELERATE)) {
        m_charInfo->m_acceleration += field_0xB4 * field_0xB0;
    }
    IntegrateMotion(&m_charInfo->m_position, &m_charInfo->m_velocity, &m_charInfo->m_acceleration,
                    1.0f, dt);

    if (m_flags.Test(FLAG_SWEEP)) {
        Vector3 movement = m_charInfo->m_position - m_previousPosition;
        Vector3 position = m_previousPosition;

        /* Matching workaround: the world getter is called on its own and its result is unused.
         * The original calls it at this point and discards r3 (USA (GUPE8P) 0x800FD408, before
         * 0 is loaded as fn_801BFC28's first argument), as the other callers of fn_801BFC28 that
         * pass 0 there do (see fn_801BFC28.h); the source form behind the call, probably a shared
         * inline wrapper, is unknown. Revisit when one of those callers or the wrapper is
         * recovered. */
        WorldSingleton::Instance();
        if (fn_801BFC28(0, &position, &movement, &m_sweepFlags, 0, 10.0f)) {
            m_charInfo->m_position = position;
            m_charInfo->m_velocity = movement * (1.0f / dt);
            m_state = STATE_BROKEN;
        }
    }

    m_previousPosition = m_charInfo->m_position;
    m_charInfo->m_acceleration.Clear();
}

void ContainerWeapon::LoadModel(int index) {
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, 0xCE);
    m_model->CreateModel(index, 1);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->field_0x54 = 0;
        attack->field_0x55 = 1;
        attack->field_0x1C = AttackCallback(boost::bind(&ContainerWeapon::OnAttack, this, _1));
    }
}

void ContainerWeapon::ReleaseModel() {
    m_behavior.reset();
    m_model->DisableAllCollisionSettings();
    m_model->DeleteAllModels();
}

} // namespace Container

/* The descriptor's first hook: adds the resource 0xCE to the resource requests
 * (RequestResourceByIndex with REQUEST_BIN). */
extern "C" void fn_800FCCC4(void) {
    RequestResourceByIndex(0xCE, REQUEST_BIN);
}

/* The descriptor's second hook: does nothing. */
extern "C" void fn_800FCCC0(void) {}

void Container::ContainerWeapon::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);
    boost::shared_ptr<GadgetPickup::PickupBase> unit =
        boost::shared_ptr<GadgetPickup::PickupBase>(new ContainerWeapon());

    unit->Initialize(owner);
    unit->ResetFromOwner(owner);
    new GadgetPickup::SetPickupBaseTask(parent, owner, unit);
}

/* The label callback of the "weapon" parameter, the table's entry 1 (behaviour inferred): the
 * weapon kind's name when fn_8005BF14 accepts the kind and the name is neither null nor empty,
 * otherwise "Not Used". Returns null for any other entry. The original returns "Not Used" in two
 * places, one for a kind without a name (USA (GUPE8P) 0x800FCA60) and one for a rejected kind
 * (0x800FCA68), so each case has its own return. */
static const char *fn_800FC9E8(GadgetParamCursor *cursor) {
    static const char *s_notUsed = "Not Used";

    if (cursor->m_index == 1) {
        int kind = cursor->m_value;

        if (fn_8005BF14(kind)) {
            const char *name = fn_8005BEEC(kind);

            if (name != 0 && strcmp(name, "") != 0) {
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
    {PARAM_SINT32, "weapon", 1, 1, 71, 0.0f, 0.0f, 0.0f, fn_800FC9E8, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_805258A4 = {
    "WEAPON_CONTAINER",
    fn_800FCCC4,
    fn_800FCCC0,
    Container::ContainerWeapon::Create,
    0,
    0,
    0xC,
    1,
    0,
    10,
    s_paramInfo,
};
