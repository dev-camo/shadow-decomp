/* The CITY_BOMB_SMALL gadget and VacuumCityBombSmall, its model while a character pulls it in
 * (classes described in CityBombSmall.h). File name inferred from the class. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The command handler and the damage callback are boost::function objects built with
 * boost::bind(&CityBombSmall::Method, this, _1); their managers, invokers and copy functions come
 * from the boost headers. */
#include "Game/Gadget/City/CityBombSmall.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CharInfoTable.h"
#include "Game/Common/CommonBomb.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Gadget/Common/MissionClearCollision.h"
#include "Game/Mission/Mission.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/SwitchManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetData.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* Set at startup to g_vacuumTargetSize / 10 (the expression VacuumContainer.cpp uses for its model
 * scale); nothing in this file reads it. */
static const float s_unusedValue = g_vacuumTargetSize / 10.0f;
/* The height of the mission target above the position it follows and the depth beyond which it is
 * not drawn (names inferred from their uses). */
static const float s_missionTargetHeight = MetersToUnits(1.6f);
static const float s_missionTargetFarDistance = MetersToUnits(40.0f);

const char *CityBombSmall::s_name = "CityBombSmall";

/* Creates a VacuumCityBombSmall from command, model, missionTarget and particleCtrl, keeps it in a
 * shared_ptr<VacuumObject> (when the allocation fails, the pointer is empty and the calls below are
 * still made through it), passes position and rotation to its virtual SetPosition and SetRotation
 * and creates a VacuumObjectTask for it, which is constructed only when the task's own allocation
 * succeeds (behaviour and name inferred from the body; confirmed cdecl, free or static member
 * function, in the North American Xbox release at 0x1D4710). The signature is inferred: the bytes
 * give six integer register arguments, but not the pointer or reference spellings or the const
 * qualifiers. */
static void CreateVacuumCityBombSmall(
    VacuumCommand *command, const Vector3 *position, const Angle3 *rotation,
    const boost::shared_ptr<GadgetModelInfo> &model,
    const boost::shared_ptr<GiMissionTarget> &missionTarget,
    const boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> &particleCtrl);

CityBombSmall::CityBombSmall(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_range(0.0f), m_state(STATE_WAITING) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CITY_BOMB_SMALL, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&CityBombSmall::OnCommand, this, _1));
    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CITYBOMBSMALL.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting(0, m_charInfo);

    {
        boost::shared_ptr<CharaColliAttack> attack(m_model->CreateAttack(0).lock());

        if (attack) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&CityBombSmall::OnDamage, this, _1)));
        }
    }

    m_target = Target::Create(m_charInfo, Target::Status::Vacuum | Target::Status::Homing |
                                              Target::Status::LookAt | Target::Status::GroupNone);
    if (g_gameState.currentStage.stage == Stage::City2) {
        m_missionTarget =
            GiMissionTarget::Create(Mission::Type::Hero, GiMissionTarget::ORIENTATION_UPRIGHT);
        m_missionTarget->SetFarDistance(s_missionTargetFarDistance);
        m_missionTarget->SetVisible(true);
    }
    UpdateModelMatrix();

    m_particleCtrl = CreateGadgetParticleCtrl();
    {
        WeakGadgetParticleCtrl weakParticleCtrl;

        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }
    m_particleCtrl->PlayRefExternal(1);
}

CityBombSmall::~CityBombSmall() {}

void CityBombSmall::Initialize() {
    RequestResource("CITYBOMBSMALL.BIN", REQUEST_BIN);
}

void CityBombSmall::Finalize() {}

void CityBombSmall::Create(SetAdapter *owner) {
    new CityBombSmall(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "Range (point)", 0, 0, 0, 50.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_cityBombSmallGadgetTypeInfo = {
    "CITY_BOMB_SMALL",
    CityBombSmall::Initialize,
    CityBombSmall::Finalize,
    CityBombSmall::Create,
    0,
    0,
    0xFA1,
    1,
    0,
    10,
    s_paramInfo,
};

void CityBombSmall::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_WAITING:
        if (g_gameState.currentStage.stage == Stage::Highway) {
            CharInfoNode *node = CharInfoTableSingleton::Instance()->Find(CharInfo::ID_BK_TANK);

            if (node) {
                boost::shared_ptr<CharInfo> charInfo = node->charInfo.lock();

                if (charInfo) {
                    Vector3 offset = m_charInfo->m_position - charInfo->m_position;

                    if (offset.Length() < m_range) {
                        m_stateFlags.Set(FLAG_TRIGGERED);
                    }
                }
            }
        }

        {
            boost::shared_ptr<CharInfo> nearest =
                PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();

            if (nearest) {
                Vector3 offset = m_charInfo->m_position - nearest->m_position;

                if (offset.Length() < m_range) {
                    m_stateFlags.Set(FLAG_TRIGGERED);
                }
            }
        }

        if (m_stateFlags.Test(FLAG_TRIGGERED)) {
            m_particleCtrl->PlayExternal(2);
            AudioManager::Instance()->Play(SE_Z1049_LASER1, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            m_state = STATE_COUNTDOWN;
            m_stateFlags.Reset(FLAG_TRIGGERED);
        }
        break;

    case STATE_COUNTDOWN:
        m_countdown -= dt;
        if (m_countdown < 0.0f || IsNearZero(m_countdown)) {
            m_model->Hide();
            m_model->DisableAllCollisionSettings();
            m_particleCtrl->Stop();

            EffectCrash3DRParams parameters(m_charInfo, 0);
            GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(1000);
            parameters.clump = static_cast<RpClump *>(
                ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
            parameters.groundY = m_charInfo->m_position.y;
            parameters.speed = 1.0f;
            parameters.bounce = 0;
            parameters.playsEffects = 1;
            SetEffectCrash3D_R(&parameters);

            CreateCommonBomb(&m_charInfo->m_position, COMMON_BOMB_NORMAL, COMMON_BOMB_HIT_ALL,
                             8.0f);
            AudioManager::Instance()->Play(SE_Z1076_BOMBEXPL2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            SwitchManager::Instance()->SetStateAndKeep(m_comId, 1);
            m_missionTarget.reset();
            m_owner->DeactivateAndKeepState();
            Finish();
        }
        break;
    }

    if (m_model) {
        m_model->Update(dt);
    }
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
}

void CityBombSmall::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void CityBombSmall::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    owner->GetParams(&m_range, sizeof(m_range));
    m_health = 5.0f;
    m_countdown = 1.0f;
    m_state = STATE_WAITING;
    m_stateFlags.Clear();
}

void CityBombSmall::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    if (m_model) {
        m_model->SetMatrix(&matrix);
    }
    if (m_target) {
        m_target->SetPosition(m_charInfo->m_position);
    }

    if (m_missionTarget) {
        Vector3 above(0.0f, s_missionTargetHeight, 0.0f);

        const Vector3 &position = above + m_charInfo->m_position;
        m_missionTarget->SetPosition(position);
    }
}

void CityBombSmall::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_VACUUM:
        if (m_state == STATE_WAITING && !m_stateFlags.Test(FLAG_TRIGGERED)) {
            CreateVacuumCityBombSmall(static_cast<VacuumCommand *>(&command),
                                      &m_charInfo->m_position, &m_charInfo->m_rotation, m_model,
                                      m_missionTarget, m_particleCtrl);
            m_model.reset();
            m_particleCtrl.reset();
            m_missionTarget.reset();
            m_state = STATE_VACUUMED;

            {
                boost::shared_ptr<Mission::Mission> mission =
                    MissionManager::Instance()->GetMission(Mission::Type::Hero).lock();

                if (mission) {
                    mission->AddCount(1, Mission::Counter::Success);
                }
            }

            SwitchManager::Instance()->SetStateAndKeep(m_comId, 1);

            {
                boost::shared_ptr<CharInfo> charInfo =
                    PlayerManager::Instance()->GetPlayerByUser(0).lock();

                if (charInfo) {
                    AddScore(charInfo, SCORE_CITY_SMALL_BOMB_2);
                }
            }

            m_owner->DeactivateAndKeepState();
            Finish();
        }
        break;
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

void CityBombSmall::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
    if (m_state == STATE_WAITING) {
        param.m_result = ATTACK_RESULT_DAMAGED;
        m_health -= param.m_damage;
        param.field_0x40 = param.m_normal;
        if (m_health < 0.0f || IsNearZero(m_health)) {
            param.m_result = ATTACK_RESULT_DESTROYED;
            if (!m_stateFlags.Test(FLAG_TRIGGERED)) {
                boost::shared_ptr<CharInfo> attacker = GetAttacker(param);
                if (attacker) {
                    AddScore(attacker, SCORE_CITY_SMALL_BOMB_1);
                }
                m_stateFlags.Set(FLAG_TRIGGERED);
            }
        }
    }
}

VacuumCityBombSmall::VacuumCityBombSmall(
    VacuumCommand *command, const boost::shared_ptr<GadgetModelInfo> &model,
    const boost::shared_ptr<GiMissionTarget> &missionTarget,
    const boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> &particleCtrl)
    : VacuumObject(SelectAbsorbVacuumKind(command), command), m_model(model),
      m_missionTarget(missionTarget), m_particleCtrl(particleCtrl) {}

VacuumCityBombSmall::~VacuumCityBombSmall() {}

void VacuumCityBombSmall::Update(float dt) {
    VacuumObject::Update(dt);

    Vector3 position = GetPosition();
    Angle3 rotation = GetRotation();

    if (m_model) {
        Matrix34 matrix(Matrix34::Translation(position));
        matrix.RotateY(rotation.y);
        matrix.RotateX(rotation.x);
        matrix.RotateZ(rotation.z);
        m_model->SetMatrix(&matrix);
        m_model->Update(dt);
    }

    if (m_missionTarget) {
        Vector3 above(0.0f, s_missionTargetHeight, 0.0f);

        const Vector3 &abovePosition = position + above;
        m_missionTarget->SetPosition(abovePosition);
    }

    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
}

void VacuumCityBombSmall::OnArrived() {}

static void CreateVacuumCityBombSmall(
    VacuumCommand *command, const Vector3 *position, const Angle3 *rotation,
    const boost::shared_ptr<GadgetModelInfo> &model,
    const boost::shared_ptr<GiMissionTarget> &missionTarget,
    const boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> &particleCtrl) {
    boost::shared_ptr<VacuumObject> vacuumObject = boost::shared_ptr<VacuumObject>(
        new VacuumCityBombSmall(command, model, missionTarget, particleCtrl));

    vacuumObject->SetPosition(position);
    vacuumObject->SetRotation(rotation);
    new VacuumObjectTask(vacuumObject);
}
