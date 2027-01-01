/* GunBuilding (class name from RTTI; the gadget's descriptor is "GUN_BUILDING"): a building with a
 * collision object and a target at (60, 55, 0) in its own frame. Each hit subtracts the attack's
 * damage from a health of 10, at most once every 0.05. When the health runs out, the building
 * breaks: it shows a break effect, switches its model to entry 1, creates an object of kind 8 and
 * removes its collision object. The switch of its com id is on while it stands and off once it is
 * broken (SwitchManager; behaviour inferred). File name inferred from the class. Method names
 * marked "(name inferred)" in the header are not original. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/City/GunBuilding.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliManager;

const char *GunBuilding::s_name = "GunBuilding";

GunBuilding::GunBuilding(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_GUN_BUILDING, CharInfo::CATEGORY_GADGET, "GunBuilding");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "GUNBUILDING.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("GunBuilding", boost::weak_ptr<CharInfo>(m_charInfo));
    ReadOwner(owner);

    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                              Target::Status::Homing | Target::Status::Weapon |
                                  Target::Status::LookAt | Target::Status::GroupGun);
    Matrix34 matrix;
    m_charInfo->GetMatrix(&matrix);
    Vector3 position = matrix.TransformPoint(Vector3(60.0f, 55.0f, 0.0f));
    m_target->SetPosition(position);

    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_colli = manager->CreateSphere(position, 10.0f, 0x200, CULLING_GROUP_TRIGGER, 0, m_charInfo,
                                    g_zeroVector);
    boost::weak_ptr<CharaColliAttack> attackWeak = manager->CreateAttack(m_colli);
    manager->SetDamageCallback(attackWeak, ATTACK_LEVEL_1,
                               AttackCallback(boost::bind(&GunBuilding::OnDamage, this, _1)));

    UpdateModelMatrix();
    m_state = STATE_INTACT;
    m_hitDelay = 0.0f;
    m_health = 10.0f;
    SwitchManager::Instance()->SetState(m_comId, 1);
}

GunBuilding::~GunBuilding() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void GunBuilding::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    m_hitDelay -= dt;
    if (m_hitDelay < 0.0f) {
        m_hitDelay = 0.0f;
    }

    switch (m_state) {
    case STATE_INTACT:
        break;

    case STATE_BREAKING:
        ShowBreakEffect();
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        m_model->CreateModel(1, 0);
        m_model->EnableCollisionSetting(1, boost::weak_ptr<CharInfo>(m_charInfo));
        Vibration::StartWithPos(8, &m_charInfo->m_position, Vibration::PAD_ALL);
        m_state = STATE_BROKEN;
        break;

    case STATE_BROKEN:
        if (m_colli) {
            m_colli.reset();
        }
        break;
    }

    UpdateModelMatrix();
}

void GunBuilding::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void GunBuilding::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_charInfo->m_rotation.x = m_charInfo->m_rotation.z = 0.0f;
    owner->GetComId(&m_comId);
}

void GunBuilding::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix(Matrix34::Translation(m_charInfo->m_position));
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void GunBuilding::OnDamage(AttackCallbackParam &param) {
    if (m_hitDelay > 0.0f) {
        return;
    }

    m_health -= param.m_damage;
    m_hitDelay = 0.05f;
    if (m_health <= 0.0f) {
        param.m_result = ATTACK_RESULT_DESTROYED;
        m_state = STATE_BREAKING;
        m_target.reset();
        SwitchManager::Instance()->SetState(m_comId, 0);
    } else {
        param.m_result = ATTACK_RESULT_DAMAGED;
    }
}

void GunBuilding::ShowBreakEffect() {
    if (m_model) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(2);

        if (partInfo) {
            ResourceManager *resources = ResourceManager::Instance();
            EffectCrash3DRParams effect(m_charInfo, 0);

            effect.speed = 1.5f;
            effect.clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
            effect.playsEffects = 1;
            effect.time = 150;
            SetEffectCrash3D_R(&effect);
        }
    }
}

void GunBuilding::Initialize() {
    RequestResource("GUNBUILDING.BIN", REQUEST_BIN);
}

void GunBuilding::Finalize() {}

void GunBuilding::Create(SetAdapter *owner) {
    new GunBuilding(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_gunBuildingGadgetTypeInfo = {
    "GUN_BUILDING",
    GunBuilding::Initialize,
    GunBuilding::Finalize,
    GunBuilding::Create,
    0,
    0,
    0x89B,
    1,
    0,
    10,
    0,
};
