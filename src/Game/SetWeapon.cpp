/* SetWeapon (class names from RTTI; the gadget's descriptor is "SET_WEAPON"): weapons lying in the
 * stage. SetWeaponTask places a weapon of the kind its "weapon" parameter selects;
 * WeaponTask::PutDown and WeaponTask::CreateOnGround put weapons down for other objects, each kept
 * by a WeaponTask for 30 seconds. A weapon is an Arms: the weapon item, the model of SETWEAPON.BIN
 * and a character info that hands the weapon to the character that uses it (behaviour inferred).
 * File name inferred from the namespace. Method names marked "(name inferred)" in the header are
 * not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The character info's command handler is a boost::function object built with
 * boost::bind(&Arms::OnCommand, this, _1); its manager, invoker and copy functions come from the
 * boost headers. */
#include <cstring>
#include "Game/SetWeapon.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharaColliBase.h"
#include "Game/CommonGadgetFile.h"
#include "Game/GadgetParamCursor.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/CharCommonCommand.h"
#include "Game/PlayerCommand.h"
#include "Game/CollisionManager.h"
#include "Game/Weapon.h"
#include "Game/ResourceRequest.h"
#include "Game/GadgetUtility.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionResult;

namespace SetWeapon {

Arms::Arms(const boost::shared_ptr<Weapon::Item> &item, u32 flag) {
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_WEAPON, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit());
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Arms::OnCommand, this, _1));

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, CommonGadgetFile::SETWEAPON_BIN);
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    m_flags.Clear();
    m_item = item;
    if (flag != 0) {
        m_flags.Set(flag);
    }

    if (m_item.get() != 0) {
        Vector2 size = Weapon::GetCollisionSize(m_item->GetKind());
        Vector3 offset(0.0f, 5.0f, 0.0f);
        boost::weak_ptr<CharaColliBase> probe = m_model->GetCollision(0);

        if (boost::shared_ptr<CharaColliBase> collision = probe.lock()) {
            collision->SetSize(size.x, 0.0f, size.y, -2);
            collision->SetRangeCenter(&offset, -2);
        }

        m_charInfo->m_weaponKind = m_item->m_kind;
    }
}

Arms::~Arms() {}

void Arms::Update(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_item.get() != 0) {
        m_item->Update(dt);
    }
}

bool Arms::IsFarFromCameras(float squaredDistance) {
    return GadgetUtility::IsFarFromCameras(&m_charInfo->m_position, squaredDistance);
}

void Arms::SetTransform(const Vector3 *position, Angle3 *rotation) {
    m_charInfo->m_position = *position;
    m_charInfo->m_rotation = *rotation;
    UpdateModels();
}

void Arms::UpdateModels() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }

    if (m_item.get() != 0 && !m_flags.Test(FLAG_KEEP_ITEM_PLACE)) {
        Vector3 position = m_charInfo->m_position;
        position.y += 5.0f;
        m_item->SetTransform(&position, &m_charInfo->m_rotation);
    }
}

void Arms::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_USE:
        if (!IsTaken() && m_item.get() != 0) {
            if (boost::shared_ptr<CharInfo> user =
                    static_cast<UseCommand &>(command).m_user.lock()) {
                user->ReceiveCommand(
                    new Player::AddWeaponCommand(m_item->m_kind, m_item->m_ammo, 4));
                if (m_model.get() != 0) {
                    m_model->DisableCollisionSetting(0);
                }
                m_flags.Set(FLAG_TAKEN);
            }
        }
        break;
    }
}

void Arms::StartBlink() {
    if (m_item.get() != 0) {
        m_item->StartBlink();
    }
}

const char *WeaponTask::s_name = "WeaponTask";

const char *SetWeaponTask::s_name = "SetWeaponTask";

WeaponTask::WeaponTask(Task *parent, boost::shared_ptr<Arms> arms) : Task(parent) {
    m_name = s_name;
    m_arms = arms;
    m_timer = 30.0f;
    m_flags.Clear();
}

WeaponTask::~WeaponTask() {}

void WeaponTask::Update(float dt) {
    m_timer -= dt;
    if (m_timer <= 0.0f) {
        m_flags.Set(FLAG_FINISH);
    } else if (m_timer <= 3.0f) {
        m_flags.Set(FLAG_ENDING);
    }

    if (!m_flags.Test(FLAG_BLINKING) && m_flags.Test(FLAG_ENDING)) {
        m_arms->StartBlink();
        m_flags.Set(FLAG_BLINKING);
    }

    if (m_arms.get() != 0) {
        if (m_arms->IsFarFromCameras(1000000.0f)) {
            m_flags.Set(FLAG_FINISH);
        } else if (m_arms->IsTaken()) {
            m_flags.Set(FLAG_FINISH);
        }
    }

    if (m_flags.Test(FLAG_FINISH)) {
        Finish();
    } else {
        m_arms->Update(dt);
    }
}

SetWeaponTask::SetWeaponTask(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_weaponParam(Weapon::Kind::HandGun) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_WEAPON, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    boost::shared_ptr<Weapon::Item> item = Weapon::CreateItem(m_weaponKind, -1);

    if (item.get() != 0) {
        m_arms = boost::shared_ptr<Arms>(new Arms(item, 0));
        UpdateArms();
    } else {
        Deactivate();
        Finish();
    }
}

SetWeaponTask::~SetWeaponTask() {}

void SetWeaponTask::UpdateBody(float dt) {
    if (m_arms.get() != 0) {
        if (m_arms->IsTaken()) {
            if (m_owner != 0) {
                m_owner->Deactivate();
            }
            Finish();
        } else {
            m_arms->Update(dt);
        }
    }
}

void SetWeaponTask::ResetFromOwner(SetAdapter *owner) {
    Weapon::Kind::Id previousKind = m_weaponKind;

    ReadOwner(owner);
    UpdateArms();

    if (previousKind != m_weaponKind && Weapon::IsAvailable(m_weaponKind)) {
        const char *name = Weapon::GetName(m_weaponKind);

        if (name != 0 && strcmp(name, "") != 0) {
            m_arms.reset();
            m_arms = boost::shared_ptr<Arms>(new Arms(Weapon::CreateItem(m_weaponKind, -1), 0));
        }
    }
}

void SetWeaponTask::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_weaponParam, sizeof(m_weaponParam));
    m_weaponKind = m_weaponParam;
    m_charInfo->m_weaponKind = m_weaponParam;
}

void SetWeaponTask::UpdateArms() {
    if (m_arms.get() != 0) {
        m_arms->SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
    }
}

} // namespace SetWeapon

void SetWeapon::SetWeaponTask::Initialize() {
    RequestResourceByIndex(CommonGadgetFile::SETWEAPON_BIN, REQUEST_BIN);
}

void SetWeapon::SetWeaponTask::Finalize() {}

void SetWeapon::SetWeaponTask::Create(SetAdapter *owner) {
    new SetWeaponTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

/* The label callback of the "weapon" parameter (name inferred): the name of the weapon kind the
 * value selects, or "Not Used" when the kind is not available or its name is empty. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static const char *s_notUsed = "Not Used";

    if (cursor->m_index == 0) {
        Weapon::Kind::Id kind = static_cast<Weapon::Kind::Id>(cursor->m_value);

        if (Weapon::IsAvailable(kind)) {
            const char *name = Weapon::GetName(kind);

            if (name != 0 && strcmp(name, "") != 0) {
                return name;
            }
            return s_notUsed;
        }
        return s_notUsed;
    }

    return 0;
}

/* The filter of WeaponTask::CreateOnGround: accepts what has flag 1 (name inferred). */
static bool IsGround(const CollisionFilterRecord *record) {
    return record->flags & 1;
}

void SetWeapon::WeaponTask::CreateOnGround(Weapon::Kind::Id kind, const Vector3 *position,
                                           Angle3 *rotation) {
    Vector3 ground = *position;
    Vector3 start;
    Vector3 end;

    start = end = *position;
    end.y -= 1000.0f;

    Line segment(start, end);
    CollisionResult *hit = CollisionManagerSingleton::Instance()->FindNearestHit(
        &segment, COLLISION_QUERY_ALL, CULLING_GROUP_8, IsGround, 0);

    if (hit != 0) {
        if (hit->GetDetail() != 0) {
            ground = hit->GetDetail()->GetPoint();
        }
        delete hit;
    }

    boost::shared_ptr<Weapon::Item> item = Weapon::CreateItem(kind, -1);

    if (item.get() != 0) {
        boost::shared_ptr<SetWeapon::Arms> arms =
            boost::shared_ptr<SetWeapon::Arms>(new SetWeapon::Arms(item, 0));

        arms->SetTransform(&ground, rotation);

        /* The parent is looked up before the allocation here (unlike in Create). */
        Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

        new SetWeapon::WeaponTask(parent, arms);
    }
}

void SetWeapon::WeaponTask::PutDown(const boost::shared_ptr<Weapon::Item> &item,
                                    const Vector3 *position, const Vector3 *direction) {
    Angle3 rotation;

    GetAngleXZ(direction, &rotation.x, &rotation.z);

    boost::shared_ptr<SetWeapon::Arms> arms = boost::shared_ptr<SetWeapon::Arms>(
        new SetWeapon::Arms(item, SetWeapon::Arms::FLAG_KEEP_ITEM_PLACE));

    arms->SetTransform(position, &rotation);

    /* The parent is looked up before the allocation here (unlike in Create). */
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SetWeapon::WeaponTask(parent, arms);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "weapon", Weapon::Kind::HandGun, Weapon::Kind::HandGun, Weapon::Kind::Count - 1,
     0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_setWeaponGadgetTypeInfo = {
    "SET_WEAPON",
    SetWeapon::SetWeaponTask::Initialize,
    SetWeapon::SetWeaponTask::Finalize,
    SetWeapon::SetWeaponTask::Create,
    0,
    0,
    0x20,
    1,
    0,
    10,
    s_paramInfo,
};
